// Copyright DaMouFinalFantasy. All Rights Reserved.

using UnrealBuildTool;

public class DaMouFinalFantasy : ModuleRules
{
	public DaMouFinalFantasy(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"DaMouCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
