// Portable core: no Unreal types inside, so the same sources build with a plain
// C++20 compiler for the unit tests outside the editor.
using UnrealBuildTool;

public class LevelQACore : ModuleRules
{
	public LevelQACore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.NoPCHs;
		bUseUnity = false;

		PublicIncludePaths.Add(ModuleDirectory + "/Public");
	}
}
