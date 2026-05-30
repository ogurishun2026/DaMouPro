// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/GAS/DamageEventTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouCombatTags.h"

UDaMouDamageEventTestGE::UDaMouDamageEventTestGE()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	FGameplayEffectExecutionDefinition ExecDef;
	ExecDef.CalculationClass = UDaMouDamageExecution::StaticClass();
	Executions.Add(ExecDef);
}

namespace DaMouDamageEventTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Source = nullptr;
		ADaMouEnemyCharacter* Target = nullptr;
		UAbilitySystemComponent* SourceASC = nullptr;
		UAbilitySystemComponent* TargetASC = nullptr;
		UDaMouAttributeSet* TargetSet = nullptr;
		UDaMouDamageEventListener* Listener = nullptr;

		bool Setup(float TgtHealth = 100.f)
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

			TargetSet->InitMaxHealth(TgtHealth);
			TargetSet->InitHealth(TgtHealth);
			TargetSet->InitDefense(0.f);

			// 订阅 Target Character 的事件
			Listener = NewObject<UDaMouDamageEventListener>(Target);
			Target->OnDamageTaken.AddDynamic(Listener, &UDaMouDamageEventListener::HandleDamage);
			Target->OnDied.AddDynamic(Listener, &UDaMouDamageEventListener::HandleDied);
			return true;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}

		// 通过 GE Apply 触发一次伤害（走真实 DamageExecution 路径）。
		void ApplyDamage(float BaseDamage)
		{
			FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
			Ctx.AddInstigator(Source, Source);
			FGameplayEffectSpecHandle Spec = SourceASC->MakeOutgoingSpec(
				UDaMouDamageEventTestGE::StaticClass(), 1.f, Ctx);
			if (Spec.IsValid())
			{
				UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
					Spec, DaMouCombatTags::Damage_Base, BaseDamage);
				SourceASC->ApplyGameplayEffectSpecToTarget(*Spec.Data.Get(), TargetASC);
			}
		}
	};
}

//-----------------------------------------------------------------------------
// 单次伤害 → OnDamageTaken 触发 1 次，Amount 与 Instigator 正确
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageEventSingleTest,
	"DaMou.Combat.Character.DamageEvent.Single",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageEventSingleTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDamageEventTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*HP=*/100.f))) { return false; }

	H.ApplyDamage(/*Base=*/30.f);

	TestEqual(TEXT("OnDamageTaken 触发 1 次"), H.Listener->DamageCount, 1);
	TestEqual(TEXT("OnDied 不触发（HP 70 > 0）"), H.Listener->DiedCount, 0);
	TestTrue(TEXT("Amount > 0"), H.Listener->LastAmount > 0.f);
	TestTrue(TEXT("Instigator = Source"), H.Listener->LastInstigator.Get() == H.Source);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 致命一击 → OnDamageTaken + OnDied 各触发 1 次
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageEventLethalTest,
	"DaMou.Combat.Character.DamageEvent.Lethal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageEventLethalTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDamageEventTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*HP=*/50.f))) { return false; }

	H.ApplyDamage(/*Base=*/200.f);  // 远超 HP

	TestEqual(TEXT("OnDamageTaken=1"), H.Listener->DamageCount, 1);
	TestEqual(TEXT("OnDied=1"), H.Listener->DiedCount, 1);
	TestEqual(TEXT("Health clamp 到 0"), H.TargetSet->GetHealth(), 0.f, 0.01f);
	TestTrue(TEXT("IsDead=true"), H.Target->IsDead());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 死后再受伤 → OnDamageTaken 仍可触发（伤害是 0），但 OnDied 不重复
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageEventDeathOnceTest,
	"DaMou.Combat.Character.DamageEvent.DeathOnce",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageEventDeathOnceTest::RunTest(const FString& Parameters)
{
	using namespace DaMouDamageEventTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*HP=*/30.f))) { return false; }

	// 第一次致命
	H.ApplyDamage(/*Base=*/100.f);
	TestEqual(TEXT("第一次 OnDied=1"), H.Listener->DiedCount, 1);

	// 第二次再打 — Health 已 0，PreAttributeChange clamp 后 Health 仍 0，
	// PostExecute 时 Health 没变化（OldHealth-Local 仍 ≤0），LocalDamage > 0 但
	// 实际 ActualDamage = 0（被 clamp 吃掉），所以 OnDamageTaken 不会再广播。
	H.ApplyDamage(/*Base=*/100.f);
	TestEqual(TEXT("第二次 OnDied 仍=1（不重复）"), H.Listener->DiedCount, 1);

	H.Teardown();
	return true;
}
