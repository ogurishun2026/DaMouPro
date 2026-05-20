// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Core/GAS/Calculations/DaMouDamageExecution.h"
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
	/** Source/Target 双 ASC 测试 harness。
	 *
	 *  GAS 在 commandlet 模式跑 Execution 需要的最小环境：
	 *    1. transient UWorld（ASC RegisterComponent 走 ensure(MyOwnerWorld)）
	 *    2. World->SpawnActor 给 ASC 一个真实 Actor owner
	 *    3. ASC->RegisterComponent 触发 OnRegister → 分配 AbilityActorInfo
	 *    4. InitAbilityActorInfo(Owner, Avatar) 串接 OwnerActor/AvatarActor
	 *    5. GE 用 TSubclassOf + MakeOutgoingSpec（GAS 标准模式），不 NewObject<UGameplayEffect>
	 *
	 *  这是 GAS 单元测试在无 PIE 场景下的标准 harness 模板。 */
	struct FDamageHarness
	{
		UWorld*                   World = nullptr;
		AActor*                   SourceActor = nullptr;
		AActor*                   TargetActor = nullptr;
		UAbilitySystemComponent*  SourceASC = nullptr;
		UAbilitySystemComponent*  TargetASC = nullptr;
		UDaMouAttributeSet*       SourceSet = nullptr;
		UDaMouAttributeSet*       TargetSet = nullptr;

		bool Setup(float SrcAttack, float TgtDefense, float TgtHealth = 100.f)
		{
			World = UWorld::CreateWorld(EWorldType::Game, /*bInformEngineOfWorld=*/false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			SourceActor = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			SourceASC   = NewObject<UAbilitySystemComponent>(SourceActor);
			SourceASC->RegisterComponent();
			// AttributeSet Outer 必须是 Actor（UAttributeSet::GetOwningActor 走 CastChecked<AActor>(GetOuter())）
			SourceSet   = NewObject<UDaMouAttributeSet>(SourceActor);
			SourceASC->AddAttributeSetSubobject<UDaMouAttributeSet>(SourceSet);
			SourceASC->InitAbilityActorInfo(SourceActor, SourceActor);
			SourceSet->InitAttackPower(SrcAttack);

			TargetActor = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			TargetASC   = NewObject<UAbilitySystemComponent>(TargetActor);
			TargetASC->RegisterComponent();
			TargetSet   = NewObject<UDaMouAttributeSet>(TargetActor);
			TargetASC->AddAttributeSetSubobject<UDaMouAttributeSet>(TargetSet);
			TargetASC->InitAbilityActorInfo(TargetActor, TargetActor);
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

		/** GAS 标准用法：传 GE class，让 ASC 内部用 CDO 构造 Spec。 */
		void ApplyDamage()
		{
			FGameplayEffectContextHandle Ctx = SourceASC->MakeEffectContext();
			FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(
				UDaMouTestDamageGE::StaticClass(), /*Level=*/1.f, Ctx);
			if (SpecHandle.IsValid())
			{
				SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
			}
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
		if (!TestTrue(TEXT("AC-1 harness setup"), H.Setup(/*Atk=*/50.f, /*Def=*/0.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage();

		TestEqual(TEXT("AC-1 Defense=0  → Health 100->50"),
			H.TargetSet->GetHealth(), 50.f, 0.01f);
		TestEqual(TEXT("AC-1 IncomingDamage 清零"),
			H.TargetSet->GetIncomingDamage(), 0.f);
		H.Teardown();
	}

	// AC-2: 防御 = 100，乘数 0.5，扣 25
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-2 harness setup"), H.Setup(/*Atk=*/50.f, /*Def=*/100.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage();

		TestEqual(TEXT("AC-2 Defense=100 → Health 100->75"),
			H.TargetSet->GetHealth(), 75.f, 0.01f);
		H.Teardown();
	}

	// AC-3: 大伤害 clamp 到 0，不出现负血
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-3 harness setup"), H.Setup(/*Atk=*/200.f, /*Def=*/0.f, /*Hp=*/100.f))) { return false; }
		H.ApplyDamage();

		TestEqual(TEXT("AC-3 大伤害 → Health clamp 到 0"),
			H.TargetSet->GetHealth(), 0.f, 0.01f);
		H.Teardown();
	}

	// AC-4: 连续两次施加，每次扣减独立、IncomingDamage 不残留
	{
		FDamageHarness H;
		if (!TestTrue(TEXT("AC-4 harness setup"), H.Setup(/*Atk=*/50.f, /*Def=*/0.f, /*Hp=*/100.f))) { return false; }

		H.ApplyDamage();
		TestEqual(TEXT("AC-4 第一次后 Health=50"),
			H.TargetSet->GetHealth(), 50.f, 0.01f);
		TestEqual(TEXT("AC-4 第一次后 IncomingDamage=0"),
			H.TargetSet->GetIncomingDamage(), 0.f);

		H.ApplyDamage();
		TestEqual(TEXT("AC-4 第二次后 Health=0（独立扣 50，无累积残留）"),
			H.TargetSet->GetHealth(), 0.f, 0.01f);
		TestEqual(TEXT("AC-4 第二次后 IncomingDamage 仍为 0"),
			H.TargetSet->GetIncomingDamage(), 0.f);
		H.Teardown();
	}

	return true;
}
