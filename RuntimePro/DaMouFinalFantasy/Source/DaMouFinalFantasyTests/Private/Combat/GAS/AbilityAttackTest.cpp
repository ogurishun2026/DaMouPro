// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/GAS/AbilityAttackTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Engine/World.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Foundation/DaMouCombatTags.h"

UDaMouAbilityAttackTestGE::UDaMouAbilityAttackTestGE()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UDaMouDamageExecution::StaticClass();
	Executions.Add(ExecDef);
}

UDaMouTestAttackAbility::UDaMouTestAttackAbility()
{
	// 在派生类构造里 hardcode 测试用 GE，避免依赖 CDO 修改时机：
	// CDO 在模块加载时创建，setter 改后还要等下一次 NewObject<Ability> 才生效，
	// 中间被 GiveAbility 触发的 CreateNewInstanceOfAbility 可能拿不到新值。
	DamageEffectClass = UDaMouAbilityAttackTestGE::StaticClass();
}

namespace DaMouAbilityAttackTests
{
	/** Ability 测试 harness：在 DamageExecutionTest 的双 Character 基础上，
	 *  额外把 UDaMouTestAttackAbility 通过 GiveAbility 注册到 Source 端，
	 *  并提供 TryActivate(EventData) helper 模拟 Ability 触发。 */
	struct FAbilityHarness
	{
		UWorld*                  World = nullptr;
		ADaMouEnemyCharacter*    Source = nullptr;
		ADaMouEnemyCharacter*    Target = nullptr;
		UAbilitySystemComponent* SourceASC = nullptr;
		UAbilitySystemComponent* TargetASC = nullptr;
		UDaMouAttributeSet*      SourceSet = nullptr;  // damage-calc-002：测 Crit 路径需暴露 Source 端
		UDaMouAttributeSet*      TargetSet = nullptr;
		FGameplayAbilitySpecHandle AttackHandle;

		bool Setup(float TgtDefense, float TgtHealth, float BaseDamage = 50.f)
		{
			World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld=*/false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			Source = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			Target = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			if (!Source || !Target) { return false; }

			Source->DispatchBeginPlay();
			Target->DispatchBeginPlay();

			SourceASC = Source->GetAbilitySystemComponent();
			TargetASC = Target->GetAbilitySystemComponent();
			SourceSet = Source->GetAttributeSet();
			TargetSet = Target->GetAttributeSet();
			if (!SourceASC || !TargetASC || !SourceSet || !TargetSet) { return false; }

			TargetSet->InitDefense(TgtDefense);
			TargetSet->InitMaxHealth(TgtHealth);
			TargetSet->InitHealth(TgtHealth);

			// 改 CDO BaseDamage：InstancedPerActor 实例 spawn 时按 CDO 复制属性。
			// DamageEffectClass 已在派生构造里 hardcode（见 UDaMouTestAttackAbility::ctor）。
			UDaMouTestAttackAbility* AbilityCDO = GetMutableDefault<UDaMouTestAttackAbility>();
			AbilityCDO->SetBaseDamageForTest(BaseDamage);

			AttackHandle = SourceASC->GiveAbility(FGameplayAbilitySpec(
				UDaMouTestAttackAbility::StaticClass(), /*Level=*/1, /*InputID=*/INDEX_NONE, Source));
			if (!AttackHandle.IsValid()) { return false; }

			// 把目标 ASC 注入实例：用 Spec.GetPrimaryInstance() 拿到 InstancedPerActor 的实例。
			// 注意：实例可能是 lazy，对 InstancedPerActor 在 GiveAbility 时已 spawn。
			FGameplayAbilitySpec* Spec = SourceASC->FindAbilitySpecFromHandle(AttackHandle);
			if (Spec)
			{
				if (UDaMouTestAttackAbility* Inst = Cast<UDaMouTestAttackAbility>(Spec->GetPrimaryInstance()))
				{
					Inst->SetTestTargetASC(TargetASC);
				}
			}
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

		/** 标准 TryActivateAbility 路径；目标已在 Setup 注入到实例。 */
		bool TryActivateAttack()
		{
			return SourceASC->TryActivateAbility(AttackHandle);
		}

		/** 清除注入的 target，让 GetAttackTargetASC 走默认路径（EventData==null → return null）。 */
		void ClearTestTarget()
		{
			FGameplayAbilitySpec* Spec = SourceASC->FindAbilitySpecFromHandle(AttackHandle);
			if (Spec)
			{
				if (UDaMouTestAttackAbility* Inst = Cast<UDaMouTestAttackAbility>(Spec->GetPrimaryInstance()))
				{
					Inst->SetTestTargetASC(nullptr);
				}
			}
		}
	};
}

//-----------------------------------------------------------------------------
// AC: GiveAbility → TriggerAbilityFromGameplayEvent → DamageGE Spec(SetByCaller)
//     → DamageExecution → IncomingDamage Meta → Health 扣减 完整链路
//
//   AC-1 GiveAbility_AssignsHandle      — Spec handle 有效、可 FindAbilitySpecFromClass 找回
//   AC-2 TryActivate_AppliesDamageSpec  — Health 按 BaseDamage × DefMul 扣减
//   AC-3 EndAbility_ClearsActiveState   — apply 后 Spec 不在 Active 列表
//   AC-4 NoTarget_DoesNotApplyDamage    — EventData 无 Target，Health 不变
//   AC-5 MissingSetByCaller_DoesNotApply — DamageExecution 直接 ApplySpec 不传 SetByCaller，Health 不变
//   AC-6 TriggersGameplayCueOnTarget    — Target 通过 IGameplayCueInterface 收到 GameplayCue.Damage.Hit
//   AC-7 CritRate1_ExecutionAppliesCritMultiplier — Source CritRate=1 → Execution capture 路径放大伤害
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityAttackTest,
	"DaMou.Combat.GAS.AbilityAttack",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityAttackTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityAttackTests;

	// AC-1: GiveAbility 后 handle 有效，FindAbilitySpecFromClass 能找回
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-1 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		TestTrue(TEXT("AC-1 GiveAbility 返回的 SpecHandle 有效"), H.AttackHandle.IsValid());
		FGameplayAbilitySpec* Spec = H.SourceASC->FindAbilitySpecFromClass(UDaMouTestAttackAbility::StaticClass());
		TestNotNull(TEXT("AC-1 FindAbilitySpecFromClass 非空"), Spec);
		H.Teardown();
	}

	// AC-2: TryActivate → DamageGE Apply → Health 100 -> 50（Def=0, Base=50, Mul=1.0）
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-2 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f, /*Base=*/50.f))) { return false; }

		const bool bActivated = H.TryActivateAttack();
		TestTrue(TEXT("AC-2 TryActivate 成功"), bActivated);
		TestEqual(TEXT("AC-2 Def=0,Base=50 → Health 100->50"),
			H.TargetSet->GetHealth(), 50.f, 0.01f);
		TestEqual(TEXT("AC-2 IncomingDamage 清零"),
			H.TargetSet->GetIncomingDamage(), 0.f);
		H.Teardown();
	}

	// AC-3: apply 后 Spec 不在 Active 列表（InstancedPerActor + Instant GE，Ability 自身 EndAbility 立即解绑）
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-3 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }
		H.TryActivateAttack();

		FGameplayAbilitySpec* Spec = H.SourceASC->FindAbilitySpecFromHandle(H.AttackHandle);
		TestNotNull(TEXT("AC-3 Spec 仍可找回"), Spec);
		if (Spec)
		{
			TestFalse(TEXT("AC-3 Ability EndAbility 后 Spec.IsActive() == false"), Spec->IsActive());
		}
		H.Teardown();
	}

	// AC-4: 无 Target → Ability 走 cancel 路径（GetAttackTargetASC 返回 null），Health 不变
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-4 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		H.ClearTestTarget();
		H.SourceASC->TryActivateAbility(H.AttackHandle);

		TestEqual(TEXT("AC-4 无 Target → Health 100 不变"),
			H.TargetSet->GetHealth(), 100.f, 0.01f);
		H.Teardown();
	}

	// AC-5: 直接 ApplyEffectSpec 不调 AssignTagSetByCallerMagnitude，
	//        DamageExecution 走 SetByCaller 缺失路径（UE_LOG Warning + return），Health 不变
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-5 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		FGameplayEffectContextHandle Ctx = H.SourceASC->MakeEffectContext();
		FGameplayEffectSpecHandle SpecHandle = H.SourceASC->MakeOutgoingSpec(
			UDaMouAbilityAttackTestGE::StaticClass(), 1.f, Ctx);
		// 故意不 AssignTagSetByCallerMagnitude — 触发 DamageExecution 的缺失分支
		H.SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), H.TargetASC);

		TestEqual(TEXT("AC-5 缺 SetByCaller → Health 100 不变"),
			H.TargetSet->GetHealth(), 100.f, 0.01f);
		H.Teardown();
	}

	// AC-6: TryActivate 后 Target 收到 GameplayCue.Damage.Hit（IGameplayCueInterface 路径）
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-6 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		// 前置：Cue 计数应为 0
		TestEqual(TEXT("AC-6 Setup 后 ReceivedCueCount=0"), H.Target->GetReceivedCueCount(), 0);

		H.TryActivateAttack();

		TestTrue(TEXT("AC-6 触发后 ReceivedCueCount > 0"),
			H.Target->GetReceivedCueCount() > 0);
		TestTrue(TEXT("AC-6 LastReceivedCueTag == GameplayCue.Damage.Hit"),
			H.Target->GetLastReceivedCueTag() == DaMouCombatTags::GameplayCue_Damage_Hit);
		H.Teardown();
	}

	// AC-7: Source CritRate=1 + CritMultiplier=3 → Execution capture 路径放大伤害
	//        Def=0, Base=50, Crit=3x → FinalDamage = 150（clamp 到 Health=0）
	//        与 AC-2 同基线对比：AC-2 用默认 CritRate=0 扣 50；这里扣 ≥100（HP=100 应 clamp 到 0）
	//        覆盖 audit M-1：CritRate/CritMultiplier 的 capture 路径在 Execution 真实生效。
	{
		FAbilityHarness H;
		if (!TestTrue(TEXT("AC-7 harness setup"), H.Setup(/*Def=*/0.f, /*Hp=*/100.f, /*Base=*/50.f))) { return false; }

		// Source 端注入暴击属性：CritRate=1 必触发；Multiplier=3 应让 Final=150
		H.SourceSet->InitCritRate(1.f);
		H.SourceSet->InitCritMultiplier(3.f);

		const bool bActivated = H.TryActivateAttack();
		TestTrue(TEXT("AC-7 TryActivate 成功"), bActivated);

		// 暴击伤害 150 > Hp 100 → clamp 到 0；同时区别于 AC-2 的 50（证明 capture 生效）
		TestEqual(TEXT("AC-7 暴击伤害 clamp 到 Health=0"),
			H.TargetSet->GetHealth(), 0.f, 0.01f);
		H.Teardown();
	}

	return true;
}
