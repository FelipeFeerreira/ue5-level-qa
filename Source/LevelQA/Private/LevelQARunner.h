#pragma once

#include "CoreMinimal.h"
#include "LevelQA/Core/Types.h"

class UWorld;

/**
 * Runs the checks and writes the two files. Kept apart from the menu and the
 * console command so a test or a commandlet can call it with its own settings.
 */
class FLevelQARunner
{
public:
	struct FRunOutcome
	{
		bool bSuccess = false;
		FString Error;
		FString MarkdownPath;
		FString LogPath;
		int32 Errors = 0;
		int32 Warnings = 0;
	};

	static FRunOutcome Run(UWorld* World, const LevelQA::Settings& Settings, const FString& OutputDirectoryOverride = FString());

	/** Console command entry point: LevelQA.Run [--max-texture N] [--budget N] */
	static void RunFromConsole(const TArray<FString>& Args, UWorld* World);

	/** Tools menu entry point: uses the level of the active editor world. */
	static void RunFromMenu();
};
