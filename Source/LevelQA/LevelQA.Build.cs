using UnrealBuildTool;

public class LevelQA : ModuleRules
{
	public LevelQA(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"UnrealEd",
			"EditorSubsystem",
			"AssetRegistry",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"Projects",
			"LevelQACore",
		});
	}
}
