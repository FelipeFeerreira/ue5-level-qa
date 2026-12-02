#include "LevelQA/Core/Analyzers.h"

#include <algorithm>
#include <map>
#include <set>
#include <sstream>

namespace LevelQA
{
namespace
{
int CountVisibleComponents(const ActorRecord& Actor)
{
	int Total = 0;
	for (const MeshComponent& Component : Actor.MeshComponents)
	{
		if (Component.bVisible) { ++Total; }
	}
	return Total;
}

// Truncates only the findings added by one rule (those from Start on), so a long
// list of one rule cannot hide the findings of the next one.
void Cap(std::vector<Finding>& In, size_t Start, int Max, const std::string& Rule, const std::string& Suffix)
{
	const int Added = static_cast<int>(In.size() - Start);
	if (Max <= 0 || Added <= Max) { return; }

	Finding More;
	More.Rule = Rule;
	More.Level = Severity::Info;
	More.Subject = Suffix;
	More.Detail = "and " + std::to_string(Added - Max) + " more not listed (raise MaxRowsPerRule to see them)";
	In.resize(Start + static_cast<size_t>(Max));
	In.push_back(More);
}
} // namespace

// 1. Actors that render geometry but cannot be hit, walked on or traced against.
void AnalyzeCollision(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out)
{
	const size_t Start = Out.size();
	for (const ActorRecord& Actor : Snapshot.Actors)
	{
		if (CountVisibleComponents(Actor) == 0) { continue; }

		bool bAnyUsable = false;
		std::vector<std::string> Reasons;
		for (const MeshComponent& Component : Actor.MeshComponents)
		{
			if (!Component.bVisible) { continue; }

			if (Component.Collision == CollisionSetup::NoCollision)
			{
				Reasons.push_back(Component.Name + ": collision disabled");
				continue;
			}
			if (Component.bMeshHasCollisionGeometry == false)
			{
				Reasons.push_back(Component.Name + ": mesh has no collision geometry");
				continue;
			}
			bAnyUsable = true;
		}

		if (bAnyUsable || Reasons.empty()) { continue; }

		Finding Found;
		Found.Rule = Rules::NoCollision;
		Found.Level = Severity::Error;
		Found.Subject = Actor.Label;
		std::ostringstream Detail;
		Detail << Actor.ClassName << " is visible but cannot be collided with (";
		for (size_t Index = 0; Index < Reasons.size(); ++Index)
		{
			if (Index > 0) { Detail << "; "; }
			Detail << Reasons[Index];
		}
		Detail << ")";
		Found.Detail = Detail.str();
		Out.push_back(Found);
	}
	Cap(Out, Start, Config.MaxRowsPerRule, Rules::NoCollision, "collision");
}

// 2. Material slots whose asset reference no longer resolves.
void AnalyzeMaterials(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out)
{
	const size_t Start = Out.size();
	for (const ActorRecord& Actor : Snapshot.Actors)
	{
		for (const MeshComponent& Component : Actor.MeshComponents)
		{
			for (const MaterialSlot& Slot : Component.Materials)
			{
				if (Slot.State != SlotState::MissingAsset) { continue; }

				Finding Found;
				Found.Rule = Rules::BrokenMaterial;
				Found.Level = Severity::Error;
				Found.Subject = Actor.Label + " / " + Component.Name + " / " + Slot.SlotName;
				Found.Detail = "material reference does not resolve: " +
					(Slot.MaterialPath.empty() ? std::string("<empty path>") : Slot.MaterialPath);
				Out.push_back(Found);
			}
		}
	}
	Cap(Out, Start, Config.MaxRowsPerRule, Rules::BrokenMaterial, "materials");
}

// 3. Same asset name in two folders: the classic "which one is the real crate"
// and a real cause of broken soft references after a rename.
void AnalyzeDuplicateNames(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out)
{
	const size_t Start = Out.size();
	std::map<std::string, std::vector<const AssetRecord*>> ByName;
	for (const AssetRecord& Asset : Snapshot.Assets)
	{
		if (Asset.bIsRedirector) { continue; }

		const size_t Slash = Asset.PackagePath.find_last_of('/');
		std::string Name = (Slash == std::string::npos) ? Asset.PackagePath : Asset.PackagePath.substr(Slash + 1);
		// Unreal object paths look like /Game/Props/SetA/Crate_SM.Crate_SM: keep the asset name only.
		const size_t Dot = Name.find('.');
		if (Dot != std::string::npos) { Name = Name.substr(0, Dot); }
		ByName[Name + "|" + Asset.ClassName].push_back(&Asset);
	}

	for (const auto& Pair : ByName)
	{
		if (Pair.second.size() < 2) { continue; }

		std::ostringstream Detail;
		Detail << Pair.second.size() << " assets named the same: ";
		for (size_t Index = 0; Index < Pair.second.size(); ++Index)
		{
			if (Index > 0) { Detail << ", "; }
			Detail << Pair.second[Index]->PackagePath;
		}

		const std::string Key = Pair.first;
		Finding Found;
		Found.Rule = Rules::DuplicateName;
		Found.Level = Severity::Warning;
		Found.Subject = Key.substr(0, Key.find('|'));
		Found.Detail = Detail.str();
		Out.push_back(Found);
	}
	Cap(Out, Start, Config.MaxRowsPerRule, Rules::DuplicateName, "duplicates");
}

// 4. Textures bigger than the project budget. Width or height of 0 means the
// thumbnail/registry did not report the size: it is skipped, never guessed.
void AnalyzeTextures(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out)
{
	const size_t Start = Out.size();
	for (const TextureRecord& Texture : Snapshot.Textures)
	{
		if (Texture.Width <= 0 && Texture.Height <= 0) { continue; }

		const int Largest = std::max(Texture.Width, Texture.Height);
		if (Largest <= Config.MaxTextureSize) { continue; }

		Finding Found;
		Found.Rule = Rules::OversizedTexture;
		Found.Level = Severity::Warning;
		Found.Subject = Texture.AssetPath;
		std::ostringstream Detail;
		Detail << Texture.Width << "x" << Texture.Height << " exceeds " << Config.MaxTextureSize
			<< " (max dimension " << Largest << ")";
		if (!Texture.UsedBy.empty()) { Detail << "; used by " << Texture.UsedBy; }
		Found.Detail = Detail.str();
		Out.push_back(Found);
	}
	Cap(Out, Start, Config.MaxRowsPerRule, Rules::OversizedTexture, "textures");
}

// 5. Per actor draw call estimate, and a warning above the budget.
void AnalyzeDrawCalls(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<DrawCallRow>& Rows,
	std::vector<Finding>& Out)
{
	const size_t Start = Out.size();
	for (const ActorRecord& Actor : Snapshot.Actors)
	{
		DrawCallRow Row;
		Row.ActorLabel = Actor.Label;
		for (const MeshComponent& Component : Actor.MeshComponents)
		{
			if (!Component.bVisible) { continue; }
			++Row.Components;
			Row.Sections += Component.SectionCount();
		}
		Row.EstimatedDrawCalls = Row.Sections;
		if (Row.EstimatedDrawCalls <= 0) { continue; }

		Rows.push_back(Row);

		if (Row.EstimatedDrawCalls <= Config.DrawCallBudgetPerActor) { continue; }

		Finding Found;
		Found.Rule = Rules::DrawCallBudget;
		Found.Level = Severity::Warning;
		Found.Subject = Actor.Label;
		std::ostringstream Detail;
		Detail << Row.EstimatedDrawCalls << " estimated draw calls (" << Row.Components << " components x sections, budget "
			<< Config.DrawCallBudgetPerActor << ")";
		Found.Detail = Detail.str();
		Out.push_back(Found);
	}

	std::stable_sort(Rows.begin(), Rows.end(), [](const DrawCallRow& A, const DrawCallRow& B)
	{
		if (A.EstimatedDrawCalls != B.EstimatedDrawCalls) { return A.EstimatedDrawCalls > B.EstimatedDrawCalls; }
		return A.ActorLabel < B.ActorLabel;
	});

	Cap(Out, Start, Config.MaxRowsPerRule, Rules::DrawCallBudget, "draw calls");
}

AnalysisResult RunAll(const LevelSnapshot& Snapshot, const Settings& Config)
{
	AnalysisResult Result;
	Result.ActorCount = static_cast<int>(Snapshot.Actors.size());
	Result.TextureCount = static_cast<int>(Snapshot.Textures.size());
	Result.AssetCount = static_cast<int>(Snapshot.Assets.size());

	for (const ActorRecord& Actor : Snapshot.Actors)
	{
		Result.MeshComponentCount += CountVisibleComponents(Actor);
	}

	AnalyzeCollision(Snapshot, Config, Result.Findings);
	AnalyzeMaterials(Snapshot, Config, Result.Findings);
	AnalyzeDuplicateNames(Snapshot, Config, Result.Findings);
	AnalyzeTextures(Snapshot, Config, Result.Findings);
	AnalyzeDrawCalls(Snapshot, Config, Result.DrawCalls, Result.Findings);

	for (const DrawCallRow& Row : Result.DrawCalls)
	{
		Result.TotalEstimatedDrawCalls += Row.EstimatedDrawCalls;
	}

	// Stable order: errors first, then warnings, then info; ties keep rule order.
	std::stable_sort(Result.Findings.begin(), Result.Findings.end(), [](const Finding& A, const Finding& B)
	{
		return static_cast<int>(A.Level) > static_cast<int>(B.Level);
	});

	return Result;
}
} // namespace LevelQA
