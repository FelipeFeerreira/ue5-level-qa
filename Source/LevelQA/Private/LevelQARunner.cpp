#include "LevelQARunner.h"

#include "LevelQASnapshotBuilder.h"

#include "LevelQA/Core/Analyzers.h"
#include "LevelQA/Core/Report.h"

#include "Editor.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
FString DefaultOutputDirectory()
{
	return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("LevelQA"));
}

void Print(const FString& Line, const bool bWarning = false)
{
	if (bWarning)
	{
		UE_LOG(LogTemp, Warning, TEXT("[LevelQA] %s"), *Line);
	}
	else
	{
		UE_LOG(LogTemp, Log, TEXT("[LevelQA] %s"), *Line);
	}
}
} // namespace

FLevelQARunner::FRunOutcome FLevelQARunner::Run(UWorld* World, const LevelQA::Settings& Settings,
	const FString& OutputDirectoryOverride)
{
	FRunOutcome Outcome;

	LevelQA::LevelSnapshot Snapshot;
	if (!FLevelQASnapshotBuilder::Capture(World, Snapshot, Outcome.Error))
	{
		return Outcome;
	}

	const LevelQA::AnalysisResult Result = LevelQA::RunAll(Snapshot, Settings);

	const FString Directory = OutputDirectoryOverride.IsEmpty() ? DefaultOutputDirectory() : OutputDirectoryOverride;
	IPlatformFile& PlatformFile = FPlatformFileManager::Get().GetPlatformFile();
	if (!PlatformFile.DirectoryExists(*Directory))
	{
		PlatformFile.CreateDirectoryTree(*Directory);
	}

	const std::string BaseUtf8 = LevelQA::SuggestFileBaseName(Snapshot, Snapshot.CapturedAtIso);
	const FString Base = FString(UTF8_TO_TCHAR(BaseUtf8.c_str()));
	Outcome.MarkdownPath = FPaths::Combine(Directory, Base + TEXT(".md"));
	Outcome.LogPath = FPaths::Combine(Directory, Base + TEXT(".log"));

	const std::string MarkdownUtf8 = LevelQA::RenderMarkdown(Snapshot, Result, Settings);
	const std::string LogUtf8 = LevelQA::RenderLog(Snapshot, Result, Settings);
	const FString Markdown = FString(UTF8_TO_TCHAR(MarkdownUtf8.c_str()));
	const FString Log = FString(UTF8_TO_TCHAR(LogUtf8.c_str()));

	if (!FFileHelper::SaveStringToFile(Markdown, *Outcome.MarkdownPath))
	{
		Outcome.Error = FString::Printf(TEXT("could not write %s"), *Outcome.MarkdownPath);
		return Outcome;
	}
	if (!FFileHelper::SaveStringToFile(Log, *Outcome.LogPath))
	{
		Outcome.Error = FString::Printf(TEXT("could not write %s"), *Outcome.LogPath);
		return Outcome;
	}

	Outcome.Errors = Result.CountBySeverity(LevelQA::Severity::Error);
	Outcome.Warnings = Result.CountBySeverity(LevelQA::Severity::Warning);
	Outcome.bSuccess = true;

	Print(FString::Printf(TEXT("actors=%d textures=%d assets=%d errors=%d warnings=%d"),
		Result.ActorCount, Result.TextureCount, Result.AssetCount, Outcome.Errors, Outcome.Warnings));
	Print(FString::Printf(TEXT("report: %s"), *Outcome.MarkdownPath));
	Print(FString::Printf(TEXT("log:    %s"), *Outcome.LogPath), Outcome.Errors > 0);

	return Outcome;
}

void FLevelQARunner::RunFromConsole(const TArray<FString>& Args, UWorld* World)
{
	LevelQA::Settings Settings;
	FString OutputDirectory;

	for (int32 Index = 0; Index + 1 < Args.Num(); ++Index)
	{
		const FString& Option = Args[Index];
		if (Option == TEXT("--max-texture"))
		{
			Settings.MaxTextureSize = FCString::Atoi(*Args[Index]);
			++Index;
		}
		else if (Option == TEXT("--budget"))
		{
			Settings.DrawCallBudgetPerActor = FCString::Atoi(*Args[Index]);
			++Index;
		}
		else if (Option == TEXT("--out"))
		{
			OutputDirectory = Args[Index];
			++Index;
		}
	}

	const FRunOutcome Outcome = Run(World, Settings, OutputDirectory);
	if (!Outcome.bSuccess)
	{
		Print(FString::Printf(TEXT("failed: %s"), *Outcome.Error), true);
	}
}

void FLevelQARunner::RunFromMenu()
{
	UWorld* World = (GEditor != nullptr) ? GEditor->GetEditorWorldContext().World() : nullptr;
	const FRunOutcome Outcome = Run(World, LevelQA::Settings());
	if (!Outcome.bSuccess)
	{
		Print(FString::Printf(TEXT("failed: %s"), *Outcome.Error), true);
	}
}
