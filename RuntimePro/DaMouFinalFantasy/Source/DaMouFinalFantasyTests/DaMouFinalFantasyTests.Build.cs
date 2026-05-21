// Copyright DaMouFinalFantasy. All Rights Reserved.

using UnrealBuildTool;

public class DaMouFinalFantasyTests : ModuleRules
{
	public DaMouFinalFantasyTests(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// 只挂到 Editor target（见 DaMouFinalFantasyEditor.Target.cs），
		// Game / Shipping target 不编译此模块。
		// IMPLEMENT_SIMPLE_AUTOMATION_TEST 宏本身只需要 Core，所以保持最小依赖。
		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"AIModule",
			"NavigationSystem",
			"DaMouCore",
			"DaMouCombat",
			"DaMouWorld",
			"DaMouAI",
			"DaMouFinalFantasy"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });

		// 强制启用 Automation 测试宏。UE 5.7 中 WITH_AUTOMATION_TESTS 默认在
		// Development Editor 下不一定为 1（76KB 空 DLL 是症状），显式定义保险。
		PublicDefinitions.Add("WITH_DEV_AUTOMATION_TESTS=1");
		PublicDefinitions.Add("WITH_AUTOMATION_TESTS=1");
	}
}
