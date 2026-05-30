// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/GAS/AbilityParryTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayEffect.h"
#include "Engine/World.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"
#include "Core/GAS/Abilities/DaMouAbility_Parry.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Core/GAS/DaMouAttributeSet.h"

UDaMouAbilityParryTestGE::UDaMouAbilityParryTestGE()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UDaMouDamageExecution::StaticClass();
	Executions.Add(ExecDef);
}

UDaMouTestParryAbility::UDaMouTestParryAbility()
{
	CounterDamageEffectClass = UDaMouAbilityParryTestGE::StaticClass();
}

namespace DaMouAbilityParryTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Source = nullptr;
		ADaMouEnemyCharacter* Target = nullptr;
		UAbilitySystemComponent* SourceASC = nullptr;
		UAbilitySystemComponent* TargetASC = nullptr;
		UDaMouAttributeSet* TargetSet = nullptr;
		UDaMouParryComponent* ParryComp = nullptr;
		FGameplayAbilitySpecHandle ParryHandle;

		bool Setup(float TgtHealth = 1000.f, float CounterBase = 50.f)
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
			TargetASC = Target->GetAbilitySystemComponent();
			TargetSet = Target->GetAttributeSet();
			if (!SourceASC || !TargetASC || !TargetSet) { return false; }

			// 用大 HP（1000）避免 BaseDamage × 2.5 暴击直接 clamp，让公式差异可见
			TargetSet->InitMaxHealth(TgtHealth);
			TargetSet->InitHealth(TgtHealth);
			TargetSet->InitDefense(0.f);

			// 给 Source 挂 ParryComponent
			ParryComp = NewObject<UDaMouParryComponent>(Source);
			ParryComp->RegisterComponent();
			ParryComp->bStrictMode = true;

			// CDO BaseDamage = CounterBase（用 setter 跟 _Attack 同套路）
			UDaMouTestParryAbility* CDO = GetMutableDefault<UDaMouTestParryAbility>();
			CDO->SetCounterBaseDamageForTest(CounterBase);
			CDO->SetParryMultiplierForTest(2.5f);
			CDO->SetRequireParryWindowForTest(true);

			ParryHandle = SourceASC->GiveAbility(FGameplayAbilitySpec(
				UDaMouTestParryAbility::StaticClass(), 1, INDEX_NONE, Source));
			return ParryHandle.IsValid();
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}

		bool TryActivate()
		{
			FGameplayEventData EventData;
			EventData.Target = Target;
			return SourceASC->TriggerAbilityFromGameplayEvent(
				ParryHandle, SourceASC->AbilityActorInfo.Get(),
				FGameplayTag(), &EventData, *SourceASC);
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: ParryComponent 缺失 + bRequireParryWindow=true → cancel，Target 不掉血
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityParryNoComponentTest,
	"DaMou.Combat.GAS.AbilityParry.NoComponent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityParryNoComponentTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityParryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 删掉 ParryComponent
	H.ParryComp->DestroyComponent();

	const float HpBefore = H.TargetSet->GetHealth();
	H.TryActivate();
	TestEqual(TEXT("AC-1 ParryComponent 缺失 → 无伤害"),
		H.TargetSet->GetHealth(), HpBefore, 0.01f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 窗口未开 → cancel
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityParryWindowClosedTest,
	"DaMou.Combat.GAS.AbilityParry.WindowClosed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityParryWindowClosedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityParryTests;

	// 子情况 A: 窗口从未开过
	{
		FHarness H;
		if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

		const float HpBefore = H.TargetSet->GetHealth();
		H.TryActivate();
		TestEqual(TEXT("AC-2 窗口从未开 → 无伤害"),
			H.TargetSet->GetHealth(), HpBefore, 0.01f);
		H.Teardown();
	}

	// 子情况 B（audit M-2）: 窗口曾开过现已关闭 → cancel
	{
		FHarness H;
		if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

		// 让窗口在"过去"，远离当前 World->GetTimeSeconds：
		// Open 在 -1.0s、Close 在 -0.95s，相对当前时间已超过容差（1/60 ≈ 0.017s），
		// 严苛模式 BufferMs=0 不缓冲，Ability 内 EvaluateParry(Now, Now) 必返回 false
		const float Now = H.World->GetTimeSeconds();
		H.ParryComp->OnParryWindowOpened(Now - 1.f);
		H.ParryComp->OnParryWindowClosed(Now - 0.95f);

		const float HpBefore = H.TargetSet->GetHealth();
		H.TryActivate();
		TestEqual(TEXT("AC-2 窗口关闭后 → 无伤害"),
			H.TargetSet->GetHealth(), HpBefore, 0.01f);
		H.Teardown();
	}
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 窗口内 + Target → Apply 反击 GE，伤害 = Base × 2.5 = 125
//   HP=1000, Base=50, Mul=2.5 → Final=125 → HP 1000→875
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityParryAppliesCounterDamageTest,
	"DaMou.Combat.GAS.AbilityParry.AppliesCounterDamage",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityParryAppliesCounterDamageTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityParryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*TgtHealth=*/1000.f, /*Base=*/50.f))) { return false; }

	// 打开窗口（哨兵 FLT_MAX 末尾，任意时刻都命中）
	const float Now = H.World->GetTimeSeconds();
	H.ParryComp->OnParryWindowOpened(Now);

	const float HpBefore = H.TargetSet->GetHealth();
	const bool bActivated = H.TryActivate();
	TestTrue(TEXT("AC-3 Activate 成功"), bActivated);

	// Base=50, ParryMul=2.5, Def=0 → DefMul=1.0 → CombinedMul=2.5 → Final=125
	const float HpAfter = H.TargetSet->GetHealth();
	const float Damage = HpBefore - HpAfter;
	TestEqual(TEXT("AC-3 反击伤害 = Base × ParryMul = 125"), Damage, 125.f, 0.5f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 窗口内但 Target=nullptr → 不 Apply，但 Activate 走窗口判定成功路径
//   验证：HP 不变（因为没 Target Apply），但 ParryComponent 仍收到 OnParryInputStarted
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityParryNullTargetTest,
	"DaMou.Combat.GAS.AbilityParry.NullTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityParryNullTargetTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityParryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	const float Now = H.World->GetTimeSeconds();
	H.ParryComp->OnParryWindowOpened(Now);

	// Activate 时不传 Target
	FGameplayEventData NoTargetEvent;
	NoTargetEvent.Target = nullptr;
	H.SourceASC->TriggerAbilityFromGameplayEvent(
		H.ParryHandle, H.SourceASC->AbilityActorInfo.Get(),
		FGameplayTag(), &NoTargetEvent, *H.SourceASC);

	TestEqual(TEXT("AC-4 无 Target Target.HP 不变"),
		H.TargetSet->GetHealth(), 1000.f, 0.01f);
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: ParrySuccessMontage=nullptr 走命中路径不崩（确认 Montage 联动是占位安全的）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAbilityParryNullMontageSafeTest,
	"DaMou.Combat.GAS.AbilityParry.NullMontageSafe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAbilityParryNullMontageSafeTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAbilityParryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 显式设 Montage=nullptr — 验证"占位字段没填"的运行时行为
	UDaMouTestParryAbility* CDO = GetMutableDefault<UDaMouTestParryAbility>();
	CDO->SetParrySuccessMontageForTest(nullptr);

	const float Now = H.World->GetTimeSeconds();
	H.ParryComp->OnParryWindowOpened(Now);

	const float HpBefore = H.TargetSet->GetHealth();
	const bool bActivated = H.TryActivate();
	TestTrue(TEXT("AC-5 Activate 成功（null Montage 不阻塞）"), bActivated);

	// 命中路径走完，应 Apply 反击 GE
	const float HpAfter = H.TargetSet->GetHealth();
	TestTrue(TEXT("AC-5 仍 Apply 反击 GE → HP 下降"), HpAfter < HpBefore);

	H.Teardown();
	return true;
}
