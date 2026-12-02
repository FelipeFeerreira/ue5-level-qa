#pragma once

#include "LevelQA/Core/Types.h"

namespace LevelQA
{
// Each analyzer returns only its own findings, so it can be unit tested alone
// and reused by an editor tool that wants a single rule.
void AnalyzeCollision(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out);
void AnalyzeMaterials(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out);
void AnalyzeDuplicateNames(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out);
void AnalyzeTextures(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<Finding>& Out);
void AnalyzeDrawCalls(const LevelSnapshot& Snapshot, const Settings& Config, std::vector<DrawCallRow>& Rows,
	std::vector<Finding>& Out);

// Runs every rule and fills the counters the report prints.
AnalysisResult RunAll(const LevelSnapshot& Snapshot, const Settings& Config);
} // namespace LevelQA
