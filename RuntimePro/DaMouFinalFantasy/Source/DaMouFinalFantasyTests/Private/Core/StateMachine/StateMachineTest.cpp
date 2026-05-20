// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/StateMachine/StateMachine.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

namespace DaMouStateMachineTests
{
	/** 测试用节点：记录 enter/exit/tick 次数 */
	struct FCountingNode : public IDaMouStateNode
	{
		FName Id;
		int32 EnterCount = 0;
		int32 ExitCount  = 0;
		int32 TickCount  = 0;
		float LastDeltaTime = 0.f;

		explicit FCountingNode(FName InId) : Id(InId) {}

		virtual FName GetStateId() const override { return Id; }
		virtual void OnEnter(FDaMouStateContext& Ctx) override { ++EnterCount; }
		virtual void OnExit(FDaMouStateContext& Ctx) override  { ++ExitCount; }
		virtual void OnTick(FDaMouStateContext& Ctx, float Dt) override
		{
			++TickCount;
			LastDeltaTime = Dt;
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 启动 + Tick + Stop 调用顺序
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStateMachineLifecycleTest,
	"DaMou.Core.StateMachine.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStateMachineLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStateMachineTests;

	auto A = MakeShared<FCountingNode>(TEXT("A"));

	FDaMouStateMachine SM;
	SM.RegisterState(A);

	TestFalse(TEXT("Not running before Start"), SM.IsRunning());

	SM.Start(TEXT("A"), FDaMouStateContext{});

	TestTrue(TEXT("Running after Start"),    SM.IsRunning());
	TestEqual(TEXT("Current=A"),             SM.GetCurrentState().ToString(), FString(TEXT("A")));
	TestEqual(TEXT("OnEnter called once"),   A->EnterCount, 1);
	TestEqual(TEXT("OnExit not called yet"), A->ExitCount,  0);

	SM.Tick(0.5f);
	SM.Tick(0.25f);
	TestEqual(TEXT("Tick called twice"),       A->TickCount, 2);
	TestEqual(TEXT("Last DeltaTime captured"), A->LastDeltaTime, 0.25f);

	SM.Stop();
	TestFalse(TEXT("Not running after Stop"), SM.IsRunning());
	TestEqual(TEXT("OnExit called on Stop"),  A->ExitCount, 1);

	// Stop 后再 Tick 不 crash 也不计数
	SM.Tick(0.1f);
	TestEqual(TEXT("Tick after Stop is no-op"), A->TickCount, 2);

	return true;
}

//-----------------------------------------------------------------------------
// AC-2: RequestTransition 受 rules + predicate 控制
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStateMachineTransitionTest,
	"DaMou.Core.StateMachine.Transition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStateMachineTransitionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStateMachineTests;

	auto A = MakeShared<FCountingNode>(TEXT("A"));
	auto B = MakeShared<FCountingNode>(TEXT("B"));
	auto C = MakeShared<FCountingNode>(TEXT("C"));

	FDaMouStateMachine SM;
	SM.RegisterState(A);
	SM.RegisterState(B);
	SM.RegisterState(C);

	// A→B 无条件；A→C 谓词永远拒绝
	SM.RegisterTransition({TEXT("A"), TEXT("B"), nullptr});
	SM.RegisterTransition({TEXT("A"), TEXT("C"),
		[](const FDaMouStateContext&) { return false; }});

	// 未启动时 RequestTransition 返回 false
	TestFalse(TEXT("Transition while not running rejected"),
		SM.RequestTransition(TEXT("B")));

	SM.Start(TEXT("A"), FDaMouStateContext{});

	// 同 state no-op
	TestFalse(TEXT("Same-state transition rejected"),
		SM.RequestTransition(TEXT("A")));

	// 无 rule 拒绝（B→A 没注册）
	// 先成功转一次到 B
	int32 BroadcastCount = 0;
	FName LastFrom, LastTo;
	SM.OnStateChanged.AddLambda(
		[&](FName From, FName To) { ++BroadcastCount; LastFrom = From; LastTo = To; });

	TestTrue(TEXT("A->B accepted"), SM.RequestTransition(TEXT("B")));
	TestEqual(TEXT("Current=B"),    SM.GetCurrentState().ToString(), FString(TEXT("B")));
	TestEqual(TEXT("Previous=A"),   SM.GetPreviousState().ToString(), FString(TEXT("A")));
	TestEqual(TEXT("A OnExit called"),  A->ExitCount,  1);
	TestEqual(TEXT("B OnEnter called"), B->EnterCount, 1);
	TestEqual(TEXT("Broadcast fired once"), BroadcastCount, 1);
	TestEqual(TEXT("Broadcast From=A"), LastFrom.ToString(), FString(TEXT("A")));
	TestEqual(TEXT("Broadcast To=B"),   LastTo.ToString(),   FString(TEXT("B")));

	// B→A 没注册：拒绝
	TestFalse(TEXT("B->A rejected (no rule)"),
		SM.RequestTransition(TEXT("A")));

	// 不存在的 state 拒绝
	TestFalse(TEXT("Transition to unknown state rejected"),
		SM.RequestTransition(TEXT("XYZ")));

	return true;
}

//-----------------------------------------------------------------------------
// AC-3: Predicate 决定能否转换
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStateMachinePredicateTest,
	"DaMou.Core.StateMachine.Predicate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStateMachinePredicateTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStateMachineTests;

	auto A = MakeShared<FCountingNode>(TEXT("A"));
	auto B = MakeShared<FCountingNode>(TEXT("B"));

	bool bGate = false;

	FDaMouStateMachine SM;
	SM.RegisterState(A);
	SM.RegisterState(B);
	SM.RegisterTransition({TEXT("A"), TEXT("B"),
		[&bGate](const FDaMouStateContext&) { return bGate; }});

	SM.Start(TEXT("A"), FDaMouStateContext{});

	TestFalse(TEXT("Closed gate rejects"), SM.RequestTransition(TEXT("B")));
	TestEqual(TEXT("Still in A"),
		SM.GetCurrentState().ToString(), FString(TEXT("A")));

	bGate = true;
	TestTrue(TEXT("Open gate accepts"), SM.RequestTransition(TEXT("B")));
	TestEqual(TEXT("Now in B"),
		SM.GetCurrentState().ToString(), FString(TEXT("B")));

	return true;
}
