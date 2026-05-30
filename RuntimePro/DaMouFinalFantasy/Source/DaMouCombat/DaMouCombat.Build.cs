// Copyright DaMouFinalFantasy. All Rights Reserved.

using UnrealBuildTool;

public class DaMouCombat : ModuleRules
{
	public DaMouCombat(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"Paper2D",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"DaMouCore"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
