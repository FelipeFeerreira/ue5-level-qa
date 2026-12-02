#pragma once

#include "LevelQA/Core/Types.h"

namespace LevelQA
{
// Markdown report: the file a level designer or a reviewer reads.
std::string RenderMarkdown(const LevelSnapshot& Snapshot, const AnalysisResult& Result, const Settings& Config);

// Plain text log: grep-able, one line per finding, for CI or a terminal.
std::string RenderLog(const LevelSnapshot& Snapshot, const AnalysisResult& Result, const Settings& Config);

// Suggested file base name, e.g. "Demo_Lvl_2026-12-02_101500".
std::string SuggestFileBaseName(const LevelSnapshot& Snapshot, const std::string& TimestampIso);
} // namespace LevelQA
