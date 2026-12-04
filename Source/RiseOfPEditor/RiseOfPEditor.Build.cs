using UnrealBuildTool;

/** Editor-only tools for RiseOfP (asset/level restoration helpers). Not part of the packaged game. */
public class RiseOfPEditor : ModuleRules
{
	public RiseOfPEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"DeveloperSettings"
		});

		PrivateDependencyModuleNames.AddRange(new string[]
		{
			"AnimGraph",
			"AnimGraphRuntime",
			"BlueprintGraph",
			"AssetRegistry",
			"ContentBrowser",
			"DesktopPlatform",
			"Foliage",
			"Json",
			"Landscape",
			"JsonUtilities",
			"RiseOfP",
			"NiagaraAnimNotifies",
			"LevelEditor",
			"MaterialEditor",
			"Niagara",
			"NiagaraCore",
			"RenderCore",
			"Settings",
			"Slate",
			"SlateCore",
			"ToolMenus",
			"UnrealEd"
		});
	}
}
