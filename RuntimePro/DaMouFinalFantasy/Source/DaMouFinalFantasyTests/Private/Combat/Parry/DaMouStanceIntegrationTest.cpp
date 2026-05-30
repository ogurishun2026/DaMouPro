// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/Parry/DaMouStanceIntegrationTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Combat/DaMouCombatComponent.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"

// combat-parry-system Story-004 架势集成测试：弹反成功/失败 → 架势更新。

namespace DaMouStanceIntegrationTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Player = nullptr;
		AActor* Enemy = nullptr;
		UDaMouCombatComponent* CombatComp = nullptr;
		UDaMouStanceSystemComponent* PlayerStance = nullptr;
		UDaMouStanceSystemComponent* EnemyStance = nullptr;
		UDaMouStanceIntegrationTestListener* Listener = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

			Player = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			Enemy = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Player || !Enemy) { return false; }

			CombatComp = NewObject<UDaMouCombatComponent>(Player);
			CombatComp->RegisterComponent();

			PlayerStance = NewObject<UDaMouStanceSystemComponent>(Player);
			PlayerStance->RegisterComponent();

			EnemyStance = NewObject<UDaMouStanceSystemComponent>(Enemy);
			EnemyStance->RegisterComponent();

			CombatComp->SetPlayerStance(PlayerStance);
			CombatComp->SetEnemyStance(EnemyStance);

			Listener = NewObject<UDaMouStanceIntegrationTestListener>(Player);
			CombatComp->OnCounterTriggered.AddDynamic(Listener, &UDaMouStanceIntegrationTestListener::HandleCounterTriggered);
			return true;
		}

		int32 CounterTriggeredCount() const { return Listener ? Listener->CounterTriggeredCount : 0; }

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 普通弹反架势变化（PlayerStance=50 → +15 → 65）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationNormalParryTest,
	"DaMou.Combat.Parry.StanceIntegration.NormalParry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationNormalParryTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 普通弹反条件：Player=50, Enemy=50 → Counter 不触发
	H.PlayerStance->SetStanceValue(50.f);
	H.EnemyStance->SetStanceValue(50.f);

	H.CombatComp->TriggerParrySuccess();

	// 普通弹反：+15
	TestEqual(TEXT("Player stance after normal parry: 50+15=65"), H.PlayerStance->GetStanceValue(), 65.f);
	TestEqual(TEXT("Counter NOT triggered"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Counter 架势变化（Player=75, Enemy=25 → Counter 触发，玩家+25=100，敌人-15=10）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationCounterTest,
	"DaMou.Combat.Parry.StanceIntegration.Counter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationCounterTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Counter 条件：Player=75, Enemy=25
	H.PlayerStance->SetStanceValue(75.f);
	H.EnemyStance->SetStanceValue(25.f);

	H.CombatComp->TriggerParrySuccess();

	// Counter：玩家+25 → 100（cap），敌人-15 → 10
	TestEqual(TEXT("Player stance after counter: 75+25=100"), H.PlayerStance->GetStanceValue(), 100.f);
	TestEqual(TEXT("Enemy stance after counter: 25-15=10"), H.EnemyStance->GetStanceValue(), 10.f);
	TestEqual(TEXT("Counter triggered once"), H.CounterTriggeredCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 弹反失败架势变化（Player=50 → -20 → 30）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationParryFailedTest,
	"DaMou.Combat.Parry.StanceIntegration.ParryFailed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationParryFailedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.PlayerStance->SetStanceValue(50.f);
	H.CombatComp->TriggerParryFailed();

	// 弹反失败：架势-20
	TestEqual(TEXT("Player stance after parry failed: 50-20=30"), H.PlayerStance->GetStanceValue(), 30.f);
	TestEqual(TEXT("Counter NOT triggered on failure"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Counter 条件不满足（Player=60, Enemy=25 → 普通弹反）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationCounterStanceTooLowTest,
	"DaMou.Combat.Parry.StanceIntegration.CounterStanceTooLow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationCounterStanceTooLowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Player=60 (<70)，不满足 Counter 条件
	H.PlayerStance->SetStanceValue(60.f);
	H.EnemyStance->SetStanceValue(25.f);

	H.CombatComp->TriggerParrySuccess();

	// 普通弹反：+15 → 75
	TestEqual(TEXT("Player stance after normal parry: 60+15=75"), H.PlayerStance->GetStanceValue(), 75.f);
	TestEqual(TEXT("Counter NOT triggered"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: Counter 条件敌人架势过高（Player=75, Enemy=40 → 普通弹反）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationCounterEnemyStanceHighTest,
	"DaMou.Combat.Parry.StanceIntegration.CounterEnemyStanceHigh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationCounterEnemyStanceHighTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Enemy=40 (>30)，不满足 Counter 条件
	H.PlayerStance->SetStanceValue(75.f);
	H.EnemyStance->SetStanceValue(40.f);

	H.CombatComp->TriggerParrySuccess();

	// 普通弹反：+15 → 90
	TestEqual(TEXT("Player stance after normal parry: 75+15=90"), H.PlayerStance->GetStanceValue(), 90.f);
	TestEqual(TEXT("Counter NOT triggered"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6: Counter 边界条件（Player=70, Enemy=30 → 可触发）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceIntegrationCounterBoundaryTest,
	"DaMou.Combat.Parry.StanceIntegration.CounterBoundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceIntegrationCounterBoundaryTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Player=70, Enemy=30 → 刚好满足 Counter 条件
	H.PlayerStance->SetStanceValue(70.f);
	H.EnemyStance->SetStanceValue(30.f);

	H.CombatComp->TriggerParrySuccess();

	// Counter：玩家+25 → 95，敌人-15 → 15
	TestEqual(TEXT("Player stance after counter: 70+25=95"), H.PlayerStance->GetStanceValue(), 95.f);
	TestEqual(TEXT("Enemy stance after counter: 30-15=15"), H.EnemyStance->GetStanceValue(), 15.f);
	TestEqual(TEXT("Counter triggered once"), H.CounterTriggeredCount(), 1);

	H.Teardown();
	return true;
}
