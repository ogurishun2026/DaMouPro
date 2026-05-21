// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/StateMachine/ChapterStateMachine.h"

// FDaMouChapterStateMachine 测试（ADR-0013 模式 + ADR-0011 §DaMouWorld）。
// 与 GameFlowStateMachine 测试同形：合法转换 / 非法转换拒绝 / 完整生命周期串通。

//-----------------------------------------------------------------------------
// AC-1: 启动后初始状态 = Idle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterStateMachineInitialTest,
	"DaMou.World.Chapter.Initial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterStateMachineInitialTest::RunTest(const FString& Parameters)
{
	FDaMouChapterStateMachine SM;
	SM.Start(/*Owner=*/nullptr);
	TestTrue(TEXT("AC-1 IsRunning"), SM.IsRunning());
	TestEqual(TEXT("AC-1 初始 = Idle"),
		(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Idle);
	SM.Stop();
	TestFalse(TEXT("AC-1 Stop 后 IsRunning=false"), SM.IsRunning());
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 完整正常生命周期 Idle → Loading → Active → Completed → Idle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterStateMachineFullLifecycleTest,
	"DaMou.World.Chapter.FullLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterStateMachineFullLifecycleTest::RunTest(const FString& Parameters)
{
	FDaMouChapterStateMachine SM;
	SM.Start(nullptr);

	TestTrue(TEXT("AC-2 BeginLoading"), SM.BeginLoading());
	TestTrue(TEXT("AC-2 IsLoading"), SM.IsLoading());

	TestTrue(TEXT("AC-2 MarkActive"), SM.MarkActive());
	TestTrue(TEXT("AC-2 IsActive"), SM.IsActive());
	TestFalse(TEXT("AC-2 不再 Loading"), SM.IsLoading());

	TestTrue(TEXT("AC-2 MarkCompleted"), SM.MarkCompleted());
	TestTrue(TEXT("AC-2 IsCompleted"), SM.IsCompleted());

	TestTrue(TEXT("AC-2 ReturnToIdle"), SM.ReturnToIdle());
	TestEqual(TEXT("AC-2 回到 Idle"),
		(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Idle);

	SM.Stop();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: Loading 取消 Loading→Idle / Active 中断 Active→Idle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterStateMachineCancelTest,
	"DaMou.World.Chapter.CancelAndAbort",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterStateMachineCancelTest::RunTest(const FString& Parameters)
{
	// Loading 取消
	{
		FDaMouChapterStateMachine SM;
		SM.Start(nullptr);
		TestTrue(TEXT("AC-3 Idle→Loading"), SM.BeginLoading());
		TestTrue(TEXT("AC-3 Loading→Idle 取消"), SM.ReturnToIdle());
		TestEqual(TEXT("AC-3 Cancel 后 Idle"),
			(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Idle);
		SM.Stop();
	}

	// Active 中断
	{
		FDaMouChapterStateMachine SM;
		SM.Start(nullptr);
		SM.BeginLoading();
		SM.MarkActive();
		TestTrue(TEXT("AC-3 Active→Idle 中断"), SM.ReturnToIdle());
		TestEqual(TEXT("AC-3 Abort 后 Idle"),
			(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Idle);
		SM.Stop();
	}
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 非法转换被拒绝
//   Idle → Active                跳过 Loading
//   Idle → Completed             跳过 Loading + Active
//   Active → Loading             已激活后再 Load 必须先回 Idle
//   Completed → Active            完成后不能直接重启，必须先回 Idle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterStateMachineIllegalTransitionTest,
	"DaMou.World.Chapter.IllegalTransition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterStateMachineIllegalTransitionTest::RunTest(const FString& Parameters)
{
	FDaMouChapterStateMachine SM;
	SM.Start(nullptr);

	TestFalse(TEXT("AC-4 Idle→Active 拒绝"), SM.MarkActive());
	TestFalse(TEXT("AC-4 Idle→Completed 拒绝"), SM.MarkCompleted());
	TestEqual(TEXT("AC-4 仍在 Idle"),
		(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Idle);

	SM.BeginLoading();
	SM.MarkActive();
	TestFalse(TEXT("AC-4 Active→Loading 拒绝"),
		SM.RequestTransition(EDaMouChapterState::Loading));
	TestEqual(TEXT("AC-4 仍在 Active"),
		(uint8)SM.GetCurrentState(), (uint8)EDaMouChapterState::Active);

	SM.MarkCompleted();
	TestFalse(TEXT("AC-4 Completed→Active 拒绝"), SM.MarkActive());
	TestFalse(TEXT("AC-4 Completed→Loading 拒绝"),
		SM.RequestTransition(EDaMouChapterState::Loading));

	SM.Stop();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: OnStateChanged 多播触发 — 监听者收到正确的 From/To
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterStateMachineSignalTest,
	"DaMou.World.Chapter.OnStateChangedSignal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterStateMachineSignalTest::RunTest(const FString& Parameters)
{
	FDaMouChapterStateMachine SM;
	int32 ChangeCount = 0;
	FName LastFrom, LastTo;
	SM.OnStateChanged().AddLambda([&](FName From, FName To)
	{
		++ChangeCount;
		LastFrom = From;
		LastTo   = To;
	});

	SM.Start(nullptr);
	SM.BeginLoading();
	TestEqual(TEXT("AC-5 Idle→Loading 触发 1 次"), ChangeCount, 1);
	TestEqual(TEXT("AC-5 LastFrom=Chapter.Idle"), LastFrom, FName(TEXT("Chapter.Idle")));
	TestEqual(TEXT("AC-5 LastTo=Chapter.Loading"), LastTo, FName(TEXT("Chapter.Loading")));

	SM.MarkActive();
	TestEqual(TEXT("AC-5 Loading→Active 累计 2 次"), ChangeCount, 2);

	// 非法转换不触发
	const int32 Before = ChangeCount;
	SM.RequestTransition(EDaMouChapterState::Loading);  // illegal Active→Loading
	TestEqual(TEXT("AC-5 非法转换不触发广播"), ChangeCount, Before);

	SM.Stop();
	return true;
}
