// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/Stance/DaMouStanceSystemTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"

// Story-001 Stance Gauge + State Machine 集成测试：架势条 + 状态切换 + Counter条件。

namespace DaMouStanceSystemTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouStanceSystemComponent* Comp = nullptr;
		UDaMouStanceSystemTestListener* Listener = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Comp = NewObject<UDaMouStanceSystemComponent>(Owner);
			Comp->RegisterComponent();

			Listener = NewObject<UDaMouStanceSystemTestListener>(Owner);
			Comp->OnStanceStateChanged.AddDynamic(Listener, &UDaMouStanceSystemTestListener::HandleStateChanged);
			return true;
		}

		int32 StateChangedCount() const { return Listener ? Listener->StateChangedCount : 0; }
		EDaMouStanceState LastState() const { return Listener ? Listener->LastNewState : EDaMouStanceState::Mid; }

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 架势值增加不溢出（Value=90, +15 → 100）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceSystemClampUpperTest,
	"DaMou.Combat.Stance.ClampUpper",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceSystemClampUpperTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceSystemTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 设置架势值为 90
	H.Comp->SetStanceValue(90.f);
	TestEqual(TEXT("Initial value"), H.Comp->GetStanceValue(), 90.f);

	// +15 应该 clamp 到 100
	H.Comp->ApplyStanceChange(15.f);
	TestEqual(TEXT("Value capped at 100"), H.Comp->GetStanceValue(), 100.f);

	// 再加更多也不会超出
	H.Comp->ApplyStanceChange(100.f);
	TestEqual(TEXT("Still 100"), H.Comp->GetStanceValue(), 100.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 架势值减少不小于0（Value=10, -20 → 0）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceSystemClampLowerTest,
	"DaMou.Combat.Stance.ClampLower",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceSystemClampLowerTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceSystemTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->SetStanceValue(10.f);
	TestEqual(TEXT("Initial value"), H.Comp->GetStanceValue(), 10.f);

	// -20 应该 clamp 到 0
	H.Comp->ApplyStanceChange(-20.f);
	TestEqual(TEXT("Value capped at 0"), H.Comp->GetStanceValue(), 0.f);

	// 再减更多也不会低于 0
	H.Comp->ApplyStanceChange(-100.f);
	TestEqual(TEXT("Still 0"), H.Comp->GetStanceValue(), 0.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 状态切换阈值正确（69→70 切换 High，70→69 切换 Mid）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceSystemStateThresholdTest,
	"DaMou.Combat.Stance.StateThreshold",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceSystemStateThresholdTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceSystemTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 初始 Mid (Value=50)
	H.Comp->SetStanceValue(50.f);
	TestEqual(TEXT("Initial state Mid"), H.Comp->GetStanceState(), EDaMouStanceState::Mid);

	// 69 → 29 (Low 边界)
	H.Comp->SetStanceValue(29.f);
	TestEqual(TEXT("State Low at 29"), H.Comp->GetStanceState(), EDaMouStanceState::Low);
	TestEqual(TEXT("StateChanged fired once"), H.StateChangedCount(), 1);

	// 29 → 30 (Mid 边界)
	H.Comp->ApplyStanceChange(1.f);
	TestEqual(TEXT("State Mid at 30"), H.Comp->GetStanceState(), EDaMouStanceState::Mid);
	TestEqual(TEXT("StateChanged fired again"), H.StateChangedCount(), 2);

	// 69 → 70 (High 边界)
	H.Comp->SetStanceValue(69.f);
	TestEqual(TEXT("State Mid at 69"), H.Comp->GetStanceState(), EDaMouStanceState::Mid);
	H.Comp->ApplyStanceChange(1.f);
	TestEqual(TEXT("State High at 70"), H.Comp->GetStanceState(), EDaMouStanceState::High);
	TestEqual(TEXT("StateChanged fired for High"), H.StateChangedCount(), 3);

	// 70 → 69 (Mid 边界)
	H.Comp->ApplyStanceChange(-1.f);
	TestEqual(TEXT("State Mid at 69"), H.Comp->GetStanceState(), EDaMouStanceState::Mid);
	TestEqual(TEXT("StateChanged fired for Mid"), H.StateChangedCount(), 4);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Counter 条件检查（架势>=70 且 敌人<=30）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceSystemCounterConditionTest,
	"DaMou.Combat.Stance.CounterCondition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceSystemCounterConditionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceSystemTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 玩家架势 75，敌人架势 25 → Counter 可能
	H.Comp->SetStanceValue(75.f);
	TestTrue(TEXT("Counter possible when stance>=70 and enemy<=30"),
		H.Comp->IsCounterPossible(25.f));

	// 玩家架势 75，敌人架势 35 → Counter 不可能
	TestFalse(TEXT("Counter NOT possible when enemy>30"),
		H.Comp->IsCounterPossible(35.f));

	// 玩家架势 65，敌人架势 25 → Counter 不可能
	H.Comp->SetStanceValue(65.f);
	TestFalse(TEXT("Counter NOT possible when stance<70"),
		H.Comp->IsCounterPossible(25.f));

	// 边界：玩家架势 70，敌人架势 30 → Counter 可能
	H.Comp->SetStanceValue(70.f);
	TestTrue(TEXT("Counter possible at exact boundary 70/30"),
		H.Comp->IsCounterPossible(30.f));

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 架势变化广播（状态切换时触发 OnStanceStateChanged）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceSystemBroadcastTest,
	"DaMou.Combat.Stance.Broadcast",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceSystemBroadcastTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceSystemTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 初始 Mid，不触发广播
	H.Comp->SetStanceValue(50.f);
	TestEqual(TEXT("No broadcast on init"), H.StateChangedCount(), 0);

	// 变化但不切换状态，不触发广播
	H.Comp->ApplyStanceChange(10.f);
	TestEqual(TEXT("No broadcast when state unchanged"), H.StateChangedCount(), 0);
	TestEqual(TEXT("Value updated"), H.Comp->GetStanceValue(), 60.f);

	// 切换状态，触发广播
	H.Comp->ApplyStanceChange(15.f);
	TestEqual(TEXT("Value after +15"), H.Comp->GetStanceValue(), 75.f);
	TestEqual(TEXT("Broadcast fired once"), H.StateChangedCount(), 1);
	TestEqual(TEXT("New state is High"), H.LastState(), EDaMouStanceState::High);

	H.Teardown();
	return true;
}
