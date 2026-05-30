// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/GAS/EnemyAttackTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameplayAbilitySpec.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/Combat/AI/DaMouCurrentTargetComponent.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Core/GAS/DaMouAttributeSet.h"

UDaMouEnemyAttackTestGE::UDaMouEnemyAttackTestGE()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UDaMouDamageExecution::StaticClass();
	Executions.Add(ExecDef);
}

UDaMouTestEnemyAttackAbility::UDaMouTestEnemyAttackAbility()
{
	DamageEffectClass = UDaMouEnemyAttackTestGE::StaticClass();
}

namespace DaMouEnemyAttackTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Source = nullptr;  // "敌人"
		ADaMouEnemyCharacter* Target = nullptr;  // 假装"玩家"（同类型不影响 AttributeSet 测试）
		UAbilitySystemComponent* SourceASC = nullptr;
		UDaMouAttributeSet* TargetSet = nullptr;
		UDaMouCurrentTargetComponent* TargetComp = nullptr;
		FGameplayAbilitySpecHandle AttackHandle;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Source = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			Target = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			if (!Source || !Target) { return false; }
			Source->DispatchBeginPlay();
			Target->DispatchBeginPlay();

			SourceASC = Source->GetAbilitySystemComponent();
			TargetSet = Target->GetAttributeSet();
			if (!SourceASC || !TargetSet) { return false; }

			TargetSet->InitMaxHealth(500.f);
			TargetSet->InitHealth(500.f);
			TargetSet->InitDefense(0.f);

			// Source 上挂 CurrentTargetComponent，模拟 AI 设过目标
			TargetComp = NewObject<UDaMouCurrentTargetComponent>(Source);
			TargetComp->RegisterComponent();

			AttackHandle = SourceASC->GiveAbility(FGameplayAbilitySpec(
				UDaMouTestEnemyAttackAbility::StaticClass(), 1, INDEX_NONE, Source));
			return AttackHandle.IsValid();
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// 没设 Target → Activate 后 Target.HP 不变（cancel 路径）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAttackNoTargetTest,
	"DaMou.Combat.GAS.EnemyAttack.NoTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAttackNoTargetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAttackTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 不调 SetCurrentTarget — TargetComp.GetCurrentTarget() = null
	const float HpBefore = H.TargetSet->GetHealth();
	H.SourceASC->TryActivateAbility(H.AttackHandle);
	TestEqual(TEXT("无 Target → HP 不变"), H.TargetSet->GetHealth(), HpBefore, 0.01f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// SetCurrentTarget(Target) 后 Activate → Target.HP 下降
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAttackWithTargetTest,
	"DaMou.Combat.GAS.EnemyAttack.WithTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAttackWithTargetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAttackTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.TargetComp->SetCurrentTarget(H.Target);

	const float HpBefore = H.TargetSet->GetHealth();
	const bool bActivated = H.SourceASC->TryActivateAbility(H.AttackHandle);
	TestTrue(TEXT("Activate 成功"), bActivated);
	TestTrue(TEXT("Target.HP 下降"), H.TargetSet->GetHealth() < HpBefore);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// SetCurrentTarget(null) → 取消，HP 不变
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAttackTargetClearedTest,
	"DaMou.Combat.GAS.EnemyAttack.TargetCleared",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAttackTargetClearedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAttackTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.TargetComp->SetCurrentTarget(H.Target);
	H.TargetComp->SetCurrentTarget(nullptr);  // 清掉

	const float HpBefore = H.TargetSet->GetHealth();
	H.SourceASC->TryActivateAbility(H.AttackHandle);
	TestEqual(TEXT("清掉 Target 后 HP 不变"), H.TargetSet->GetHealth(), HpBefore, 0.01f);

	H.Teardown();
	return true;
}
