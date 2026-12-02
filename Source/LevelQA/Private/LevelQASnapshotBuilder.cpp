#include "LevelQASnapshotBuilder.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/EngineVersion.h"
#include "Misc/Paths.h"
#include "UObject/UObjectGlobals.h"

namespace
{
LevelQA::CollisionSetup MapCollision(ECollisionEnabled::Type In)
{
	switch (In)
	{
	case ECollisionEnabled::NoCollision:
		return LevelQA::CollisionSetup::NoCollision;
	case ECollisionEnabled::QueryOnly:
		return LevelQA::CollisionSetup::QueryOnly;
	case ECollisionEnabled::QueryAndPhysics:
		return LevelQA::CollisionSetup::BlockAll;
	default:
		return LevelQA::CollisionSetup::Custom;
	}
}

IAssetRegistry* GetAssetRegistry()
{
	FAssetRegistryModule& Module = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry"));
	return &Module.Get();
}
} // namespace

bool FLevelQASnapshotBuilder::Capture(UWorld* World, LevelQA::LevelSnapshot& Out, FString& OutError,
	const FCaptureOptions& Options)
{
	if (World == nullptr)
	{
		OutError = TEXT("no world loaded: open a level first");
		return false;
	}

	if (World->WorldType != EWorldType::Editor)
	{
		OutError = TEXT("the current world is not an editor world (play-in-editor running?): stop PIE and run again");
		return false;
	}

	FString MapName = World->GetMapName();
	MapName.RemoveFromStart(UWorld::StreamingLevelsPrefix);
	Out.LevelName = std::string(TCHAR_TO_UTF8(*MapName));
	Out.LevelPath = std::string(TCHAR_TO_UTF8(*World->GetPathName()));
	Out.EngineVersion = std::string(TCHAR_TO_UTF8(*FEngineVersion::Current().ToString(EVersionComponent::Patch)));
	Out.CapturedAtIso = std::string(TCHAR_TO_UTF8(*FDateTime::UtcNow().ToString(TEXT("%Y-%m-%dT%H:%M:%SZ"))));

	// --- actors --------------------------------------------------------------
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor->IsA<AWorldSettings>())
		{
			continue;
		}

		LevelQA::ActorRecord Record;
		Record.Label = std::string(TCHAR_TO_UTF8(*Actor->GetActorLabel()));
		Record.ClassName = std::string(TCHAR_TO_UTF8(*Actor->GetClass()->GetName()));
		if (Actor->GetLevel() != nullptr)
		{
			Record.LevelPath = std::string(TCHAR_TO_UTF8(*Actor->GetLevel()->GetPathName()));
		}

		TArray<UMeshComponent*> MeshComponents;
		Actor->GetComponents<UMeshComponent>(MeshComponents);

		for (UMeshComponent* MeshComponent : MeshComponents)
		{
			if (!IsValid(MeshComponent))
			{
				continue;
			}

			LevelQA::MeshComponent Component;
			Component.Name = std::string(TCHAR_TO_UTF8(*MeshComponent->GetName()));
			Component.bVisible = MeshComponent->IsVisible();
			Component.Collision = MapCollision(MeshComponent->GetCollisionEnabled());
			Component.bMeshHasCollisionGeometry = true;

			if (const UStaticMeshComponent* StaticMeshComponent = Cast<UStaticMeshComponent>(MeshComponent))
			{
				if (const UStaticMesh* Mesh = StaticMeshComponent->GetStaticMesh())
				{
					Component.MeshPath = std::string(TCHAR_TO_UTF8(*Mesh->GetPathName()));
					// No body setup means no simple collision was ever imported or built for this mesh.
					Component.bMeshHasCollisionGeometry = (Mesh->GetBodySetup() != nullptr);
				}
			}

			const TArray<FName>& SlotNames = MeshComponent->GetMaterialSlotNames();
			const int32 SlotCount = MeshComponent->GetNumMaterials();
			for (int32 SlotIndex = 0; SlotIndex < SlotCount; ++SlotIndex)
			{
				LevelQA::MaterialSlot Slot;
				Slot.SlotName = SlotNames.IsValidIndex(SlotIndex)
					? std::string(TCHAR_TO_UTF8(*SlotNames[SlotIndex].ToString()))
					: ("Slot" + std::to_string(SlotIndex));

				if (const UMaterialInterface* Material = MeshComponent->GetMaterial(SlotIndex))
				{
					Slot.MaterialPath = std::string(TCHAR_TO_UTF8(*Material->GetPathName()));
					Slot.State = LevelQA::SlotState::Bound;
				}
				else if (MeshComponent->OverrideMaterials.IsValidIndex(SlotIndex)
					&& MeshComponent->OverrideMaterials[SlotIndex] != nullptr)
				{
					// The editor kept a reference that does not resolve any more.
					Slot.MaterialPath = std::string(TCHAR_TO_UTF8(*MeshComponent->OverrideMaterials[SlotIndex]->GetPathName()));
					Slot.State = LevelQA::SlotState::MissingAsset;
				}
				else
				{
					Slot.State = LevelQA::SlotState::NullSlot;
				}

				Component.Materials.push_back(Slot);
			}

			Record.MeshComponents.push_back(Component);
		}

		Out.Actors.push_back(Record);
	}

	IAssetRegistry* AssetRegistry = GetAssetRegistry();
	if (AssetRegistry == nullptr)
	{
		OutError = TEXT("asset registry unavailable");
		return false;
	}

	TArray<FString> Roots = Options.ContentRoots;
	if (Roots.Num() == 0)
	{
		Roots.Add(TEXT("/Game"));
	}

	// --- textures: dimensions are read from the loaded asset, because the
	// registry does not publish a reliable size tag for every texture type.
	{
		FARFilter TextureFilter;
		TextureFilter.bRecursivePaths = true;
		for (const FString& Root : Roots)
		{
			TextureFilter.PackagePaths.Add(FName(*Root));
		}
		TextureFilter.ClassPaths.Add(UTexture2D::StaticClass()->GetClassPathName());

		TArray<FAssetData> TextureAssets;
		AssetRegistry->GetAssets(TextureFilter, TextureAssets);
		TextureAssets.Sort([](const FAssetData& A, const FAssetData& B)
		{
			return A.GetObjectPathString() < B.GetObjectPathString();
		});

		int32 Loaded = 0;
		for (const FAssetData& Data : TextureAssets)
		{
			LevelQA::TextureRecord Texture;
			Texture.AssetPath = std::string(TCHAR_TO_UTF8(*Data.GetObjectPathString()));

			if (Loaded < Options.MaxTextureLoads)
			{
				if (const UTexture2D* LoadedTexture = Cast<UTexture2D>(Data.GetAsset()))
				{
					Texture.Width = LoadedTexture->GetSizeX();
					Texture.Height = LoadedTexture->GetSizeY();
					++Loaded;
				}
			}

			Out.Textures.push_back(Texture);
		}
	}

	// --- all assets, for duplicate names -------------------------------------
	{
		FARFilter AssetFilter;
		AssetFilter.bRecursivePaths = true;
		for (const FString& Root : Roots)
		{
			AssetFilter.PackagePaths.Add(FName(*Root));
		}

		TArray<FAssetData> AllAssets;
		AssetRegistry->GetAssets(AssetFilter, AllAssets);
		AllAssets.Sort([](const FAssetData& A, const FAssetData& B)
		{
			return A.GetObjectPathString() < B.GetObjectPathString();
		});

		for (const FAssetData& Data : AllAssets)
		{
			LevelQA::AssetRecord Asset;
			Asset.PackagePath = std::string(TCHAR_TO_UTF8(*Data.GetObjectPathString()));
			Asset.ClassName = std::string(TCHAR_TO_UTF8(*Data.AssetClassPath.GetAssetName().ToString()));
			Asset.bIsRedirector = (Asset.ClassName == "ObjectRedirector");
			Out.Assets.push_back(Asset);
		}
	}

	return true;
}
