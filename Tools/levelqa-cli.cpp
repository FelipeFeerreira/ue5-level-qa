// Command line front end for the portable core: same analysis, no editor.
// Used by CI and by whoever wants the numbers without opening Unreal.
//   ./build/levelqa-cli [--out DIR] [--max-texture N] [--budget N]
#include "LevelQA/Core/Analyzers.h"
#include "LevelQA/Core/DemoFixture.h"
#include "LevelQA/Core/Report.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

int main(int ArgCount, char** Args)
{
	LevelQA::Settings Config;
	std::string OutDir = "docs";

	for (int Index = 1; Index < ArgCount; ++Index)
	{
		const std::string Arg = Args[Index];
		const bool bHasValue = (Index + 1 < ArgCount);
		if (Arg == "--out" && bHasValue) { OutDir = Args[++Index]; }
		else if (Arg == "--max-texture" && bHasValue) { Config.MaxTextureSize = std::atoi(Args[++Index]); }
		else if (Arg == "--budget" && bHasValue) { Config.DrawCallBudgetPerActor = std::atoi(Args[++Index]); }
		else if (Arg == "--help" || Arg == "-h")
		{
			std::cout << "usage: levelqa-cli [--out DIR] [--max-texture N] [--budget N]\n";
			return 0;
		}
		else
		{
			std::cerr << "unknown argument: " << Arg << "\n";
			return 2;
		}
	}

	const LevelQA::LevelSnapshot Snapshot = LevelQA::BuildDemoSnapshot();
	const LevelQA::AnalysisResult Result = LevelQA::RunAll(Snapshot, Config);
	const std::string Base = LevelQA::SuggestFileBaseName(Snapshot, Snapshot.CapturedAtIso);

	const std::string MarkdownPath = OutDir + "/example-report.md";
	const std::string LogPath = OutDir + "/example-report.log";

	std::ofstream Markdown(MarkdownPath);
	if (!Markdown) { std::cerr << "cannot write " << MarkdownPath << "\n"; return 3; }
	Markdown << LevelQA::RenderMarkdown(Snapshot, Result, Config);
	Markdown.close();

	std::ofstream Log(LogPath);
	if (!Log) { std::cerr << "cannot write " << LogPath << "\n"; return 3; }
	Log << LevelQA::RenderLog(Snapshot, Result, Config);
	Log.close();

	std::cout << "wrote " << MarkdownPath << " and " << LogPath << " (base " << Base << ")\n"
		<< "actors=" << Result.ActorCount << " errors=" << Result.CountBySeverity(LevelQA::Severity::Error)
		<< " warnings=" << Result.CountBySeverity(LevelQA::Severity::Warning) << "\n";
	return 0;
}
