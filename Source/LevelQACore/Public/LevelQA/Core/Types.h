// Portable core types for the LevelQA plugin.
// Deliberately free of Unreal Engine headers: the same .cpp files build under
// UBT (module LevelQACore) and under a plain C++20 compiler for the unit tests.
#pragma once

#include <string>
#include <vector>

namespace LevelQA
{
enum class Severity : int
{
	Info = 0,
	Warning = 1,
	Error = 2
};

enum class CollisionSetup : int
{
	BlockAll,   // CollisionEnabled == QueryAndPhysics
	QueryOnly,  // QueryOnly
	NoCollision,
	Custom      // explicit profile that is not BlockAll
};

enum class SlotState : int
{
	Bound,        // material reference resolves to an asset
	NullSlot,     // slot left empty (renders with the default material)
	MissingAsset  // reference points at an asset that no longer exists
};

struct MaterialSlot
{
	std::string SlotName;
	std::string MaterialPath;
	SlotState State = SlotState::Bound;
};

struct MeshComponent
{
	std::string Name;
	std::string MeshPath;
	bool bVisible = true;
	CollisionSetup Collision = CollisionSetup::BlockAll;
	bool bMeshHasCollisionGeometry = true;
	std::vector<MaterialSlot> Materials;

	// Estimated draw call sections for the visible component: one per material
	// slot, and one for the default material when no slot is set. Upper bound:
	// it ignores instancing and HISM merging, which only ever lower the number.
	int SectionCount() const { return Materials.empty() ? 1 : static_cast<int>(Materials.size()); }
};

struct ActorRecord
{
	std::string Label;
	std::string ClassName;
	std::string LevelPath;
	bool bMobilityStatic = true;
	std::vector<MeshComponent> MeshComponents;
};

struct TextureRecord
{
	std::string AssetPath;
	int Width = 0;
	int Height = 0;
	std::string UsedBy; // actor label or material that points at it, informational
};

struct AssetRecord
{
	std::string PackagePath; // /Game/Props/Crate/Crate_SM
	std::string ClassName;   // StaticMesh, Material, Texture2D, ...
	bool bIsRedirector = false;
};

struct LevelSnapshot
{
	std::string LevelName;
	std::string LevelPath;
	std::string EngineVersion;
	std::string CapturedAtIso;

	std::vector<ActorRecord> Actors;
	std::vector<TextureRecord> Textures;
	std::vector<AssetRecord> Assets;
};

struct Finding
{
	std::string Rule;
	Severity Level = Severity::Warning;
	std::string Subject;
	std::string Detail;
};

struct DrawCallRow
{
	std::string ActorLabel;
	int Components = 0;
	int Sections = 0;
	int EstimatedDrawCalls = 0;
};

struct Settings
{
	int MaxTextureSize = 2048;
	int DrawCallBudgetPerActor = 24;
	int MaxRowsPerRule = 40;      // keeps the report readable in the console
};

struct AnalysisResult
{
	std::vector<Finding> Findings;
	std::vector<DrawCallRow> DrawCalls;

	int ActorCount = 0;
	int MeshComponentCount = 0;
	int TextureCount = 0;
	int AssetCount = 0;
	int TotalEstimatedDrawCalls = 0;

	int CountBySeverity(Severity Wanted) const
	{
		int Total = 0;
		for (const Finding& F : Findings)
		{
			if (F.Level == Wanted) { ++Total; }
		}
		return Total;
	}

	int CountByRule(const std::string& Rule) const
	{
		int Total = 0;
		for (const Finding& F : Findings)
		{
			if (F.Rule == Rule) { ++Total; }
		}
		return Total;
	}
};

// Rule identifiers, shared by the report writer, the log writer and the tests.
namespace Rules
{
inline const std::string NoCollision = "ActorNoCollision";
inline const std::string BrokenMaterial = "BrokenMaterialReference";
inline const std::string DuplicateName = "AssetDuplicateName";
inline const std::string DrawCallBudget = "DrawCallBudgetPerActor";
inline const std::string OversizedTexture = "OversizedTexture";
}

const char* SeverityName(Severity Level);
} // namespace LevelQA
