// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Foundation/DaMouCombatTags.h"
#include "Combat/GAS/DamageExecutionTest.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

UDaMouTestDamageGE::UDaMouTestDamageGE()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UDaMouDamageExecution::StaticClass();
	Executions.Add(ExecDef);
}

namespace DaMouDamageExecutionTests
{
	/** Source/Target 双 Character + 双 ASC 测试 harness。
	 *
	 *  v2 改造（SetByCaller 路径）：
	 *    - 用 ADaMouCharacterBase 派生实体替代裸 AActor + 手挂 ASC，验证真实
	 *      Character 生命周期（CDO 子对象 / BeginPlay InitAbilityActorInfo / GiveAbility 链路）
	 *    - 伤害值由 ApplyDamage 通过 SetByCaller(Damage.Base) 注入，DamageExecution
	 *      不再 capture Source.AttackPower
	 *
	 *  必须显式 DispatchBeginPlay：transient World 不会自动跑 BeginPlay，需要
	 *  手动触发以确保 InitAbilityActorInfo 走完。 */
	struct FDamageHarness
	{
		UWorld*                   World = nullptr;
		ADaMouEnemyCharacter*     SourceActor = nullptr;  // 用 Enemy 派生类即可：Source 在本测试只是 Spec 发起方，无业务身份
		ADaMouEnemyCharacter*     TargetActor = nullptr;
		UAbilitySystemComponent*  SourceASC = nullptr;
		UAbilitySystemComponent*  TargetASC = nullptr;
		UDaMouAttributeSet*       SourceSet = nullptr;
		UDaMouAttributeSet*       TargetSet = nullptr;

		bool Setup(float TgtDefense, float TgtHealth = 100.f)
		{
			World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld=*/false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			// 两端都 Spawn EnemyCharacter（非 Abstract）：CharacterBase 是 Abstract，
			// 不能直接 SpawnActor。Player 在 Game 壳模块，本测试不引入跨模块依赖。
			SourceActor = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			TargetActor = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			if (!SourceActor || !TargetActor) { return false; }

			// transient World 不自动跑 BeginPlay；手动触发以走 InitAbilityActorInfo。
			SourceActor->DispatchBeginPlay();
			TargetActor->DispatchBeginPlay();

			SourceASC = SourceActor->GetAbilitySystemComponent();
			TargetASC = TargetActor->GetAbilitySystemComponent();
			SourceSet = SourceActor->GetAttributeSet();
			TargetSet = TargetActor->GetAttributeSet();
			if (!SourceASC || !TargetASC || !SourceSet || !TargetSet) { return false; }

			// AttributeSet 构造函数默认 Health=100/Max=100/Atk=10/Def=0；
			// 这里按测试场景覆盖 Target 端 Defense + Health。
			TargetSet->InitDefense(TgtDefense);
			TargetSet->InitMaxHealth(TgtHealth);
			TargetSet->InitHealth(TgtHealth);
			return true;
		}

		void Teardown()
		{
			if (World)
			{
				World->DestroyWorld(/*bBroadcastWorldDestroyedEvent=*/false);
				World = nullptr;
			}
		}

		/** GAS 标准用法 + SetByCaller 注入本次伤害 base 值。 */
		void ApplyDamage(float BaseDamageValue)
		{
			FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(
				UDaMouTestDamageGE::StaticClass(), /*Level=*/1.f, Ctx);
			if (!SpecHandle.IsValid()) { return; }

			UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
				SpecHandle, DaMouCombatTags::Damage_Base, BaseDamageValue);

			SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
		}
	};
}

//-----------------------------------------------------------------------------
// AC: GE Execution → DamageCalc → IncomingDamage Meta → Health 扣减闭环
//   - AC-1: Defense=0,   AttackPower=50  → Health 100→50  (mul=1.0, dmg=50)
//   - AC-2: Defense=100, AttackPower=50  → Health 100→75  (mul=0.5, dmg=25)
//   - AC-3: Defense=0,   AttackPower=200 → Health 100→0   (clamp 不出现负血)
//   - AC-4: 重复施加，IncomingDamage 不残留累积
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageExecutionTest,
	"DaMou.Combat.GAS.DamageExecution",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageExecutionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDamageExecutionTests;

	// AC-1: 防御为 0，全额伤害
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-1 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage(/*BaseDamage=*/50.f);

		TestEqual(TEXT("AC-1 Defense=0  → Health 100->50"),
			H.TargetSet->GetHealth(), 50.f, 0.01f);
		TestEqual(TEXT("AC-1 IncomingDamage 清零"),
			H.TargetSet->GetIncomingDamage(), 0.f);
		H.Teardown();
	}

	// AC-2: 防御 = 100，乘数 0.5，扣 25
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-2 harness setup"), H.Setup(/*Def=*/100.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage(/*BaseDamage=*/50.f);

		TestEqual(TEXT("AC-2 Defense=100 → Health 100->75"),
			H.TargetSet->GetHealth(), 75.f, 0.01f);
		H.Teardown();
	}

	// AC-3: 大伤害 clamp 到 0，不出现负血
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-3 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage(/*BaseDamage=*/200.f);

		TestEqual(TEXT("AC-3 大伤害 → Health clamp 到 0"),
			H.TargetSet->GetHealth(), 0.f, 0.01f);
		H.Teardown();
	}

	// AC-4: 连续两次施加，每次扣减独立、IncomingDamage 不残留
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-4 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		H.ApplyDamage(/*BaseDamage=*/50.f);
		TestEqual(TEXT("AC-4 第一次后 Health=50"),
			H.TargetSet->GetHealth(), 50.f, 0.01f);
		TestEqual(TEXT("AC-4 第一次后 IncomingDamage=0"),
			H.TargetSet->GetIncomingDamage(), 0.f);

		H.ApplyDamage(/*BaseDamage=*/50.f);
		TestEqual(TEXT("AC-4 第二次后 Health=0（独立扣 50，无累积残留）"),
			H.TargetSet->GetHealth(), 0.f, 0.01f);
		TestEqual(TEXT("AC-4 第二次后 IncomingDamage 仍为 0"),
			H.TargetSet->GetIncomingDamage(), 0.f);
		H.Teardown();
	}

	return true;
}
