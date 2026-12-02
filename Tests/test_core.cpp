// Standalone unit tests for the LevelQA core. No Unreal Engine needed:
//   make run        (or ./build/test_core)
#include "LevelQA/Core/Analyzers.h"
#include "LevelQA/Core/DemoFixture.h"
#include "LevelQA/Core/Report.h"

#include <iostream>
#include <string>

namespace
{
int GFailures = 0;
int GChecks = 0;

void Check(bool Condition, const std::string& What, int Line)
{
	++GChecks;
	if (!Condition)
	{
		++GFailures;
		std::cout << "FAIL  line " << Line << ": " << What << "\n";
	}
}

bool Contains(const std::string& Haystack, const std::string& Needle)
{
	return Haystack.find(Needle) != std::string::npos;
}

using namespace LevelQA;
} // namespace

int main()
{
	const LevelSnapshot Snapshot = BuildDemoSnapshot();
	const Settings Config;
	const AnalysisResult Result = RunAll(Snapshot, Config);

	// --- fixture shape -------------------------------------------------------
	Check(Result.ActorCount == 53, "fixture has 53 actors, got " + std::to_string(Result.ActorCount), __LINE__);
	Check(Result.TextureCount == 30, "fixture has 30 textures, got " + std::to_string(Result.TextureCount), __LINE__);
	Check(Result.AssetCount == 48, "fixture has 48 assets, got " + std::to_string(Result.AssetCount), __LINE__);

	// --- rule 1: actors without collision ------------------------------------
	Check(Result.CountByRule(Rules::NoCollision) == 4,
		"4 actors without collision (3 disabled + 1 mesh without geometry), got "
			+ std::to_string(Result.CountByRule(Rules::NoCollision)), __LINE__);
	{
		std::vector<Finding> Only;
		AnalyzeCollision(Snapshot, Config, Only);
		bool bSawStatue = false;
		for (const Finding& One : Only)
		{
			if (One.Subject == "SM_Statue") { bSawStatue = Contains(One.Detail, "no collision geometry"); }
		}
		Check(bSawStatue, "statue reported with the mesh-geometry reason", __LINE__);
	}

	// --- rule 2: broken material references ----------------------------------
	Check(Result.CountByRule(Rules::BrokenMaterial) == 4,
		"4 broken material slots, got " + std::to_string(Result.CountByRule(Rules::BrokenMaterial)), __LINE__);

	// --- rule 3: duplicate asset names ---------------------------------------
	Check(Result.CountByRule(Rules::DuplicateName) == 3,
		"3 duplicate name groups, got " + std::to_string(Result.CountByRule(Rules::DuplicateName)), __LINE__);
	{
		bool bRedirectorSkipped = true;
		for (const Finding& One : Result.Findings)
		{
			if (One.Rule == Rules::DuplicateName && One.Subject == "BP_Old") { bRedirectorSkipped = false; }
		}
		Check(bRedirectorSkipped, "redirectors do not count as duplicates", __LINE__);
	}

	// --- rule 4: oversized textures ------------------------------------------
	Check(Result.CountByRule(Rules::OversizedTexture) == 5,
		"5 oversized textures, got " + std::to_string(Result.CountByRule(Rules::OversizedTexture)), __LINE__);
	{
		bool bUnknownSkipped = true;
		for (const Finding& One : Result.Findings)
		{
			if (One.Rule == Rules::OversizedTexture && Contains(One.Subject, "T_NoThumb")) { bUnknownSkipped = false; }
		}
		Check(bUnknownSkipped, "a texture with no reported size is skipped, not guessed", __LINE__);
	}

	// --- rule 5: draw calls per actor ----------------------------------------
	Check(Result.CountByRule(Rules::DrawCallBudget) == 2,
		"2 actors over the draw call budget, got " + std::to_string(Result.CountByRule(Rules::DrawCallBudget)), __LINE__);
	Check(!Result.DrawCalls.empty() && Result.DrawCalls[0].ActorLabel == "SM_Tower_A",
		"draw call table is sorted, heaviest first", __LINE__);
	Check(!Result.DrawCalls.empty() && Result.DrawCalls[0].EstimatedDrawCalls == 30,
		"Tower A estimates 5 components x 6 sections = 30, got "
			+ std::to_string(Result.DrawCalls.empty() ? -1 : Result.DrawCalls[0].EstimatedDrawCalls), __LINE__);

	// --- settings change the outcome ----------------------------------------
	{
		Settings Strict;
		Strict.MaxTextureSize = 1024;
		Strict.DrawCallBudgetPerActor = 1;
		const AnalysisResult StrictResult = RunAll(Snapshot, Strict);
		Check(StrictResult.CountByRule(Rules::OversizedTexture) == 29,
			"with a 1024 budget every known texture is oversized (29 of 30), got "
				+ std::to_string(StrictResult.CountByRule(Rules::OversizedTexture)), __LINE__);
		Check(StrictResult.CountByRule(Rules::DrawCallBudget) > 2, "stricter budget flags more actors", __LINE__);
	}

	// --- severity ordering ---------------------------------------------------
	{
		bool bOrdered = true;
		int Previous = 99;
		for (const Finding& One : Result.Findings)
		{
			if (static_cast<int>(One.Level) > Previous) { bOrdered = false; }
			Previous = static_cast<int>(One.Level);
		}
		Check(bOrdered, "findings are sorted errors first", __LINE__);
	}

	// --- per rule truncation (regression: one long list must not hide another) --
	{
		Settings Terse;
		Terse.MaxRowsPerRule = 2;
		const AnalysisResult TerseResult = RunAll(Snapshot, Terse);
		Check(TerseResult.CountByRule(Rules::NoCollision) == 3,
			"collision keeps 2 rows + 1 truncation marker, got "
				+ std::to_string(TerseResult.CountByRule(Rules::NoCollision)), __LINE__);
		Check(TerseResult.CountByRule(Rules::OversizedTexture) == 3,
			"oversized textures keep 2 rows + 1 truncation marker, got "
				+ std::to_string(TerseResult.CountByRule(Rules::OversizedTexture)), __LINE__);
		Check(TerseResult.CountByRule(Rules::DuplicateName) == 3,
			"duplicate names keep 2 rows + 1 truncation marker, got "
				+ std::to_string(TerseResult.CountByRule(Rules::DuplicateName)), __LINE__);
		// Collision has 4 rows: with a cap of 2 it must shrink, and still be there
		// even though the texture rule alone produced 5 rows.
		Settings Roomier;
		Roomier.MaxRowsPerRule = 5;
		const AnalysisResult RoomierResult = RunAll(Snapshot, Roomier);
		Check(RoomierResult.CountByRule(Rules::BrokenMaterial) == 4,
			"a rule under the cap keeps every row, got "
				+ std::to_string(RoomierResult.CountByRule(Rules::BrokenMaterial)), __LINE__);
		Check(RoomierResult.CountByRule(Rules::OversizedTexture) == 5,
			"exactly at the cap nothing is dropped, got "
				+ std::to_string(RoomierResult.CountByRule(Rules::OversizedTexture)), __LINE__);
	}

	// --- report writers ------------------------------------------------------
	const std::string Markdown = RenderMarkdown(Snapshot, Result, Config);
	Check(Contains(Markdown, "# Level QA report"), "markdown has a title", __LINE__);
	Check(Contains(Markdown, "| Actors | 53 |"), "markdown summary carries the real actor count", __LINE__);
	Check(Contains(Markdown, "Actors without collision"), "markdown has the collision section", __LINE__);
	Check(Contains(Markdown, "SM_Statue"), "markdown lists a real finding", __LINE__);
	Check(Contains(Markdown, "estimated draw calls"), "markdown labels the draw call estimate", __LINE__);

	const std::string Log = RenderLog(Snapshot, Result, Config);
	Check(Contains(Log, "[LevelQA][ERROR] ActorNoCollision subject=\"SM_Fence_01\""), "log line is grep-able", __LINE__);
	Check(Contains(Log, "summary actors=53"), "log ends with a summary line", __LINE__);

	// --- file name hygiene ---------------------------------------------------
	const std::string Base = SuggestFileBaseName(Snapshot, "2026-12-02T10:15:00Z");
	Check(Base == "Demo_Lvl_2026-12-02T101500", "file base name is sanitised, got " + Base, __LINE__);

	// --- readouts ------------------------------------------------------------
	std::cout << "\nactors=" << Result.ActorCount
		<< " meshComponents=" << Result.MeshComponentCount
		<< " estimatedDrawCalls=" << Result.TotalEstimatedDrawCalls
		<< " textures=" << Result.TextureCount
		<< " assets=" << Result.AssetCount
		<< " errors=" << Result.CountBySeverity(Severity::Error)
		<< " warnings=" << Result.CountBySeverity(Severity::Warning) << "\n";
	std::cout << GChecks - GFailures << "/" << GChecks << " checks passed\n";
	return GFailures == 0 ? 0 : 1;
}
