// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/Stance/DaMouCounterTriggerTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"

// Story-003 Counter Trigger 集成测试：弹反成功/失败 → Counter 判定。

namespace DaMouCounterTriggerTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouStanceSystemComponent* Comp = nullptr;
		UDaMouCounterTriggerTestListener* Listener = nullptr;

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

			Listener = NewObject<UDaMouCounterTriggerTestListener>(Owner);
			Comp->OnCounterTriggered.AddDynamic(Listener, &UDaMouCounterTriggerTestListener::HandleCounterTriggered);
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
// AC-1: Counter 触发完整流程（PlayerValue=75, EnemyStance=25 → Counter 触发）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerFullTest,
	"DaMou.Combat.Stance.CounterTrigger.Full",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerFullTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// PlayerValue=75, EnemyStance=25 → Counter 条件满足
	H.Comp->SetStanceValue(75.f);
	H.Comp->OnParrySuccess(25.f);

	// Counter 触发：架势+25 → 100（cap），广播 Counter 事件
	TestEqual(TEXT("Counter: stance capped at 100"), H.Comp->GetStanceValue(), 100.f);
	TestEqual(TEXT("Counter triggered once"), H.CounterTriggeredCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 玩家架势不足不触发 Counter（PlayerValue=60, EnemyStance=25 → 正常弹反）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerStanceTooLowTest,
	"DaMou.Combat.Stance.CounterTrigger.StanceTooLow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerStanceTooLowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// PlayerValue=60 (<70)，不满足 Counter 条件
	H.Comp->SetStanceValue(60.f);
	H.Comp->OnParrySuccess(25.f);

	// 普通弹反：架势+15 → 75，Counter 不触发
	TestEqual(TEXT("Normal parry: stance 60+15=75"), H.Comp->GetStanceValue(), 75.f);
	TestEqual(TEXT("Counter NOT triggered"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 敌人架势过高不触发 Counter（PlayerValue=75, EnemyStance=40 → 正常弹反）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerEnemyStanceHighTest,
	"DaMou.Combat.Stance.CounterTrigger.EnemyStanceHigh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerEnemyStanceHighTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// EnemyStance=40 (>30)，不满足 Counter 条件
	H.Comp->SetStanceValue(75.f);
	H.Comp->OnParrySuccess(40.f);

	// 普通弹反：架势+15 → 90，Counter 不触发
	TestEqual(TEXT("Normal parry: stance 75+15=90"), H.Comp->GetStanceValue(), 90.f);
	TestEqual(TEXT("Counter NOT triggered"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 弹反失败处理（OnParryFailed → 架势-10）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerParryFailedTest,
	"DaMou.Combat.Stance.CounterTrigger.ParryFailed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerParryFailedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 即使架势满足 Counter 条件，弹反失败也不触发 Counter
	H.Comp->SetStanceValue(75.f);
	H.Comp->OnParryFailed();

	// 弹反失败：架势-10 → 65，Counter 不触发
	TestEqual(TEXT("Parry failed: stance 75-10=65"), H.Comp->GetStanceValue(), 65.f);
	TestEqual(TEXT("Counter NOT triggered on failure"), H.CounterTriggeredCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: Counter 边界条件（PlayerValue=70, EnemyStance=30 → 可触发）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerBoundaryTest,
	"DaMou.Combat.Stance.CounterTrigger.Boundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerBoundaryTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// PlayerValue=70, EnemyStance=30 → 刚好满足 Counter 条件
	H.Comp->SetStanceValue(70.f);
	H.Comp->OnParrySuccess(30.f);

	// Counter 触发：架势+25 → 95
	TestEqual(TEXT("Counter at exact boundary: stance 70+25=95"), H.Comp->GetStanceValue(), 95.f);
	TestEqual(TEXT("Counter triggered once at boundary"), H.CounterTriggeredCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6: 连续 Counter 触发（连续两次成功弹反）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCounterTriggerConsecutiveTest,
	"DaMou.Combat.Stance.CounterTrigger.Consecutive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCounterTriggerConsecutiveTest::RunTest(const FString& Parameters)
{
	using namespace DaMouCounterTriggerTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 第一次 Counter
	H.Comp->SetStanceValue(70.f);
	H.Comp->OnParrySuccess(30.f);
	TestEqual(TEXT("First counter: 70+25=95"), H.Comp->GetStanceValue(), 95.f);
	TestEqual(TEXT("First counter triggered"), H.CounterTriggeredCount(), 1);

	// 第二次 Counter
	H.Comp->OnParrySuccess(30.f);
	TestEqual(TEXT("Second counter: 95+25=120 → cap 100"), H.Comp->GetStanceValue(), 100.f);
	TestEqual(TEXT("Second counter triggered"), H.CounterTriggeredCount(), 2);

	H.Teardown();
	return true;
}
