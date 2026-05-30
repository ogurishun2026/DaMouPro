// Copyright DaMouFinalFantasy. All Rights Reserved.

using UnrealBuildTool;

public class DaMouAI : ModuleRules
{
	public DaMouAI(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"AIModule",          // AAIController / UAIPerceptionComponent 等
			"GameplayTasks",     // AAIController 自带依赖
			"GameplayAbilities", // ADR-0014：AIController 决策需 ASC.TryActivateAbilityByClass
			"GameplayTags",      // GameplayTags / FGameplayTag 接口稳定性
			"NavigationSystem",  // AAIController.MoveToActor / PathFollowing 用
			"DaMouCore",
			"DaMouCombat"        // 引用 ADaMouEnemyCharacter / GAS Attribute 等
		});

		PrivateDependencyModuleNames.AddRange(new string[] { });
	}
}
