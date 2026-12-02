#include "LevelQA/Core/Report.h"

#include <algorithm>
#include <sstream>
#include <vector>

namespace LevelQA
{
namespace
{
std::string Cell(const std::string& Text)
{
	// Pipes and newlines would break the markdown table.
	std::string Out;
	Out.reserve(Text.size());
	for (const char Ch : Text)
	{
		if (Ch == '|') { Out += "\\|"; }
		else if (Ch == '\n') { Out += ' '; }
		else { Out += Ch; }
	}
	return Out.empty() ? std::string("(none)") : Out;
}

std::vector<const Finding*> OfRule(const AnalysisResult& Result, const std::string& Rule)
{
	std::vector<const Finding*> Picked;
	for (const Finding& One : Result.Findings)
	{
		if (One.Rule == Rule) { Picked.push_back(&One); }
	}
	return Picked;
}

void RuleSection(std::ostringstream& Out, const AnalysisResult& Result, const std::string& Rule,
	const std::string& Title, const std::string& WhatItMeans, const char* Columns)
{
	const std::vector<const Finding*> Picked = OfRule(Result, Rule);
	Out << "### " << Title << "\n\n";
	Out << "*" << WhatItMeans << "*\n\n";
	Out << "**Found: " << Picked.size() << "**\n\n";
	if (Picked.empty())
	{
		Out << "Nothing to report.\n\n";
		return;
	}
	Out << Columns << "\n";
	for (const Finding* One : Picked)
	{
		Out << "| " << (One->Level == Severity::Info ? "info" : SeverityName(One->Level)) << " | `"
			<< Cell(One->Subject) << "` | " << Cell(One->Detail) << " |\n";
	}
	Out << "\n";
}
} // namespace

std::string RenderMarkdown(const LevelSnapshot& Snapshot, const AnalysisResult& Result, const Settings& Config)
{
	std::ostringstream Out;
	Out << "# Level QA report — " << (Snapshot.LevelName.empty() ? std::string("(unsaved level)") : Snapshot.LevelName) << "\n\n";
	Out << "| Field | Value |\n|---|---|\n";
	Out << "| Level | `" << Cell(Snapshot.LevelPath) << "` |\n";
	Out << "| Engine | " << (Snapshot.EngineVersion.empty() ? "not reported" : Snapshot.EngineVersion) << " |\n";
	Out << "| Captured (UTC) | " << (Snapshot.CapturedAtIso.empty() ? "not reported" : Snapshot.CapturedAtIso) << " |\n";
	Out << "| Budgets | texture max dimension " << Config.MaxTextureSize << ", draw calls per actor "
		<< Config.DrawCallBudgetPerActor << " |\n\n";

	Out << "## Summary\n\n";
	Out << "| Metric | Count |\n|---|---|\n";
	Out << "| Actors | " << Result.ActorCount << " |\n";
	Out << "| Visible mesh components | " << Result.MeshComponentCount << " |\n";
	Out << "| Estimated draw calls (whole level) | " << Result.TotalEstimatedDrawCalls << " |\n";
	Out << "| Textures scanned | " << Result.TextureCount << " |\n";
	Out << "| Assets scanned | " << Result.AssetCount << " |\n";
	Out << "| Errors | " << Result.CountBySeverity(Severity::Error) << " |\n";
	Out << "| Warnings | " << Result.CountBySeverity(Severity::Warning) << " |\n\n";

	Out << "| Rule | Errors | Warnings |\n|---|---|---|\n";
	const std::pair<std::string, std::string> RuleList[] = {
		{Rules::NoCollision, "actors visible without collision"},
		{Rules::BrokenMaterial, "broken material references"},
		{Rules::DuplicateName, "duplicate asset names"},
		{Rules::DrawCallBudget, "actors over the draw call budget"},
		{Rules::OversizedTexture, "textures over the size budget"},
	};
	for (const auto& Rule : RuleList)
	{
		int Errors = 0;
		int Warnings = 0;
		for (const Finding& One : Result.Findings)
		{
			if (One.Rule != Rule.first) { continue; }
			if (One.Level == Severity::Error) { ++Errors; }
			else if (One.Level == Severity::Warning) { ++Warnings; }
		}
		Out << "| " << Rule.second << " | " << Errors << " | " << Warnings << " |\n";
	}
	Out << "\n";

	Out << "## Findings\n\n";
	RuleSection(Out, Result, Rules::NoCollision, "Actors without collision",
		"Visible mesh actors that cannot be hit, walked on or traced against.", "| Severity | Actor | Detail |\n|---|---|---|");
	RuleSection(Out, Result, Rules::BrokenMaterial, "Broken material references",
		"A slot points at a material that no longer resolves; the mesh renders with the default material.",
		"| Severity | Actor / component / slot | Detail |\n|---|---|---|");
	RuleSection(Out, Result, Rules::DuplicateName, "Duplicate asset names",
		"Same name in two folders makes soft references ambiguous and survives a rename as a silent break.",
		"| Severity | Name | Detail |\n|---|---|---|");
	RuleSection(Out, Result, Rules::OversizedTexture, "Oversized textures",
		"Max dimension above the project budget; memory and streaming cost with no visual gain at gameplay distance.",
		"| Severity | Texture | Detail |\n|---|---|---|");
	RuleSection(Out, Result, Rules::DrawCallBudget, "Draw calls per actor",
		"Estimate = visible components x material sections. Upper bound: instancing and HISM merging are not counted.",
		"| Severity | Actor | Detail |\n|---|---|---|");

	Out << "## Draw calls per actor (top 10)\n\n";
	if (Result.DrawCalls.empty())
	{
		Out << "No visible mesh components.\n\n";
	}
	else
	{
		Out << "| Actor | Components | Sections | Estimated draw calls |\n|---|---|---|---|\n";
		const size_t Limit = std::min<size_t>(10, Result.DrawCalls.size());
		for (size_t Index = 0; Index < Limit; ++Index)
		{
			const DrawCallRow& Row = Result.DrawCalls[Index];
			Out << "| `" << Cell(Row.ActorLabel) << "` | " << Row.Components << " | " << Row.Sections << " | "
				<< Row.EstimatedDrawCalls << " |\n";
		}
		Out << "\n";
	}

	Out << "---\n\nGenerated by LevelQA " << "\xE2\x80\x94" << " counts come from the level as loaded in the editor; "
		<< "nothing here is estimated except the draw call column, which is labelled as such.\n";
	return Out.str();
}

std::string RenderLog(const LevelSnapshot& Snapshot, const AnalysisResult& Result, const Settings& Config)
{
	std::ostringstream Out;
	Out << "[LevelQA] run level=" << (Snapshot.LevelPath.empty() ? "<unsaved>" : Snapshot.LevelPath)
		<< " engine=" << (Snapshot.EngineVersion.empty() ? "unknown" : Snapshot.EngineVersion)
		<< " captured=" << (Snapshot.CapturedAtIso.empty() ? "unknown" : Snapshot.CapturedAtIso) << "\n";
	Out << "[LevelQA] budgets textureMax=" << Config.MaxTextureSize << " drawCallsPerActor=" << Config.DrawCallBudgetPerActor << "\n";

	for (const Finding& One : Result.Findings)
	{
		std::string Tag = "[LevelQA][INFO]";
		if (One.Level == Severity::Error) { Tag = "[LevelQA][ERROR]"; }
		else if (One.Level == Severity::Warning) { Tag = "[LevelQA][WARN]"; }
		Out << Tag << " " << One.Rule << " subject=\"" << One.Subject << "\" detail=\"" << One.Detail << "\"\n";
	}

	Out << "[LevelQA] summary actors=" << Result.ActorCount << " meshComponents=" << Result.MeshComponentCount
		<< " estimatedDrawCalls=" << Result.TotalEstimatedDrawCalls << " textures=" << Result.TextureCount
		<< " assets=" << Result.AssetCount << " errors=" << Result.CountBySeverity(Severity::Error)
		<< " warnings=" << Result.CountBySeverity(Severity::Warning) << "\n";
	return Out.str();
}

std::string SuggestFileBaseName(const LevelSnapshot& Snapshot, const std::string& TimestampIso)
{
	std::string Name = Snapshot.LevelName.empty() ? std::string("UnsavedLevel") : Snapshot.LevelName;
	for (char& Ch : Name)
	{
		const bool bSafe = (Ch >= 'a' && Ch <= 'z') || (Ch >= 'A' && Ch <= 'Z') || (Ch >= '0' && Ch <= '9') || Ch == '_' || Ch == '-';
		if (!bSafe) { Ch = '_'; }
	}
	std::string Stamp;
	for (const char Ch : TimestampIso)
	{
		if ((Ch >= '0' && Ch <= '9') || Ch == '-' || Ch == 'T') { Stamp += Ch; }
	}
	return Name + "_" + (Stamp.empty() ? std::string("no_timestamp") : Stamp);
}
} // namespace LevelQA
