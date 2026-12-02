#pragma once

#include "CoreMinimal.h"
#include "LevelQA/Core/Types.h"

class UWorld;

/**
 * The only place in the plugin that knows about Unreal types.
 * It walks the loaded level and the asset registry and fills the portable
 * snapshot the analyzers work on. Everything interesting is testable without
 * an editor because this file is a thin, dumb reader.
 */
class FLevelQASnapshotBuilder
{
public:
	struct FCaptureOptions
	{
		/** Hard cap on textures loaded to read their dimensions. */
		int32 MaxTextureLoads = 8192;
		/** Content roots to scan for duplicate names and textures. */
		TArray<FString> ContentRoots;
	};

	static bool Capture(UWorld* World, LevelQA::LevelSnapshot& Out, FString& OutError,
		const FCaptureOptions& Options = FCaptureOptions());
};
