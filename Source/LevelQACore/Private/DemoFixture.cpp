#include "LevelQA/Core/DemoFixture.h"

namespace LevelQA
{
namespace
{
MaterialSlot Bound(const std::string& Name, const std::string& Path)
{
	MaterialSlot Slot;
	Slot.SlotName = Name;
	Slot.MaterialPath = Path;
	Slot.State = SlotState::Bound;
	return Slot;
}

MaterialSlot Missing(const std::string& Name, const std::string& Path)
{
	MaterialSlot Slot;
	Slot.SlotName = Name;
	Slot.MaterialPath = Path;
	Slot.State = SlotState::MissingAsset;
	return Slot;
}

MeshComponent Component(const std::string& Name, int Sections, const std::string& MaterialPath)
{
	MeshComponent Out;
	Out.Name = Name;
	Out.MeshPath = "/Game/Props/" + Name + "." + Name;
	for (int Index = 0; Index < Sections; ++Index)
	{
		Out.Materials.push_back(Bound("Slot" + std::to_string(Index), MaterialPath));
	}
	return Out;
}

ActorRecord Actor(const std::string& Label, const std::string& ClassName)
{
	ActorRecord Out;
	Out.Label = Label;
	Out.ClassName = ClassName;
	Out.LevelPath = "/Game/Maps/Demo_Lvl.Demo_Lvl";
	return Out;
}

AssetRecord Asset(const std::string& Path, const std::string& ClassName, bool bRedirector = false)
{
	AssetRecord Out;
	Out.PackagePath = Path;
	Out.ClassName = ClassName;
	Out.bIsRedirector = bRedirector;
	return Out;
}
} // namespace

LevelSnapshot BuildDemoSnapshot()
{
	LevelSnapshot Snapshot;
	Snapshot.LevelName = "Demo_Lvl";
	Snapshot.LevelPath = "/Game/Maps/Demo_Lvl.Demo_Lvl";
	Snapshot.EngineVersion = "5.4 (fixture)";
	Snapshot.CapturedAtIso = "2026-12-02T10:00:00Z";

	// 44 clean props: one component, one material slot, collision on.
	for (int Index = 0; Index < 44; ++Index)
	{
		const std::string Suffix = (Index < 10) ? "0" + std::to_string(Index) : std::to_string(Index);
		ActorRecord Prop = Actor("SM_Crate_" + Suffix, "StaticMeshActor");
		Prop.MeshComponents.push_back(Component("StaticMeshComponent", 1, "/Game/Materials/M_Rock.M_Rock"));
		Snapshot.Actors.push_back(Prop);
	}

	// 3 fences with collision deliberately turned off.
	for (int Index = 1; Index <= 3; ++Index)
	{
		ActorRecord Fence = Actor("SM_Fence_0" + std::to_string(Index), "StaticMeshActor");
		MeshComponent Slot = Component("StaticMeshComponent", 1, "/Game/Materials/M_Metal.M_Metal");
		Slot.Collision = CollisionSetup::NoCollision;
		Fence.MeshComponents.push_back(Slot);
		Snapshot.Actors.push_back(Fence);
	}

	// 1 statue whose mesh never imported collision geometry.
	{
		ActorRecord Statue = Actor("SM_Statue", "StaticMeshActor");
		MeshComponent Slot = Component("StaticMeshComponent", 1, "/Game/Materials/M_Marble.M_Marble");
		Slot.bMeshHasCollisionGeometry = false;
		Statue.MeshComponents.push_back(Slot);
		Snapshot.Actors.push_back(Statue);
	}

	// 2 doors and 1 console with material slots that no longer resolve.
	{
		ActorRecord Console = Actor("SM_Console", "StaticMeshActor");
		MeshComponent Slot = Component("StaticMeshComponent", 4, "/Game/Materials/M_Metal.M_Metal");
		Slot.Materials[0] = Bound("Screen", "/Game/Materials/M_Screen.M_Screen");
		Slot.Materials[1] = Missing("Panel", "/Game/Materials/Deleted/M_ControlPanel.M_ControlPanel");
		Slot.Materials[2] = Missing("Vents", "/Game/Materials/Deleted/M_Vent.M_Vent");
		Console.MeshComponents.push_back(Slot);
		Snapshot.Actors.push_back(Console);

		for (int Index = 1; Index <= 2; ++Index)
		{
			ActorRecord Door = Actor("SM_Door_0" + std::to_string(Index), "StaticMeshActor");
			MeshComponent DoorSlot = Component("StaticMeshComponent", 2, "/Game/Materials/M_Wood.M_Wood");
			DoorSlot.Materials[1] = Missing("Handle", "/Game/Materials/Deleted/M_Handle.M_Handle");
			Door.MeshComponents.push_back(DoorSlot);
			Snapshot.Actors.push_back(Door);
		}
	}

	// 2 towers that blow the per actor draw call budget.
	{
		ActorRecord TowerA = Actor("SM_Tower_A", "StaticMeshActor");
		for (int Index = 0; Index < 5; ++Index)
		{
			TowerA.MeshComponents.push_back(Component("Floor_" + std::to_string(Index), 6, "/Game/Materials/M_Concrete.M_Concrete"));
		}
		Snapshot.Actors.push_back(TowerA);

		ActorRecord TowerB = Actor("SM_Tower_B", "StaticMeshActor");
		for (int Index = 0; Index < 3; ++Index)
		{
			TowerB.MeshComponents.push_back(Component("Rail_" + std::to_string(Index), 9, "/Game/Materials/M_Concrete.M_Concrete"));
		}
		Snapshot.Actors.push_back(TowerB);
	}

	// Textures: 24 inside budget, 5 over it, 1 with no reported size (skipped).
	for (int Index = 0; Index < 24; ++Index)
	{
		TextureRecord Texture;
		Texture.AssetPath = "/Game/Textures/T_Prop_" + std::to_string(Index) + ".T_Prop_" + std::to_string(Index);
		Texture.Width = 2048;
		Texture.Height = 1024;
		Snapshot.Textures.push_back(Texture);
	}
	const int Oversized[5][2] = {{4096, 4096}, {8192, 512}, {4096, 2048}, {512, 8192}, {8192, 8192}};
	for (int Index = 0; Index < 5; ++Index)
	{
		TextureRecord Texture;
		Texture.AssetPath = "/Game/Textures/T_Big_" + std::to_string(Index) + ".T_Big_" + std::to_string(Index);
		Texture.Width = Oversized[Index][0];
		Texture.Height = Oversized[Index][1];
		Texture.UsedBy = "SM_Tower_A";
		Snapshot.Textures.push_back(Texture);
	}
	{
		TextureRecord Unknown;
		Unknown.AssetPath = "/Game/Textures/T_NoThumb.T_NoThumb";
		Snapshot.Textures.push_back(Unknown); // 0x0: size not reported, must be skipped
	}

	// Assets: 40 unique, 3 duplicate name groups (2 each), 2 redirectors sharing a name.
	for (int Index = 0; Index < 40; ++Index)
	{
		Snapshot.Assets.push_back(Asset("/Game/Props/Unique/Asset_" + std::to_string(Index), "StaticMesh"));
	}
	Snapshot.Assets.push_back(Asset("/Game/Props/SetA/Crate_SM", "StaticMesh"));
	Snapshot.Assets.push_back(Asset("/Game/Props/SetB/Crate_SM", "StaticMesh"));
	Snapshot.Assets.push_back(Asset("/Game/Materials/M_Rock", "Material"));
	Snapshot.Assets.push_back(Asset("/Game/Props/Materials/M_Rock", "Material"));
	Snapshot.Assets.push_back(Asset("/Game/Textures/T_Grid", "Texture2D"));
	Snapshot.Assets.push_back(Asset("/Game/Props/Textures/T_Grid", "Texture2D"));
	Snapshot.Assets.push_back(Asset("/Game/Legacy/BP_Old", "Blueprint", true));
	Snapshot.Assets.push_back(Asset("/Game/BP_Old", "Blueprint", true));

	return Snapshot;
}
} // namespace LevelQA
