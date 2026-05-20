// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Core/StateMachine/GameFlowStateMachine.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target

namespace DaMouGameFlowTests
{
	static int32 AsInt(EDaMouGameFlowState S) { return static_cast<int32>(S); }
}

//-----------------------------------------------------------------------------
// AC-1: 启动后默认状态 = Boot
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameFlowInitialTest,
	"DaMou.Core.GameFlow.Initial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameFlowInitialTest::RunTest(const FString& Parameters)
{
	using namespace DaMouGameFlowTests;

	FDaMouGameFlowStateMachine SM;
	TestFalse(TEXT("Not running before Start"), SM.IsRunning());

	SM.Start(nullptr);
	TestTrue(TEXT("Running after Start"), SM.IsRunning());
	TestEqual(TEXT("Initial state = Boot"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::Boot));
	TestFalse(TEXT("Not InChapter flow yet"), SM.IsInChapterFlow());
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Boot → Loading → MainMenu 标准启动路径
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameFlowBootToMenuTest,
	"DaMou.Core.GameFlow.BootToMenu",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameFlowBootToMenuTest::RunTest(const FString& Parameters)
{
	using namespace DaMouGameFlowTests;

	FDaMouGameFlowStateMachine SM;
	SM.Start(nullptr);

	TestTrue(TEXT("Boot -> Loading accepted"),  SM.GoToLoading());
	TestEqual(TEXT("Current=Loading"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::Loading));

	TestTrue(TEXT("Loading -> MainMenu accepted"), SM.GoToMainMenu());
	TestEqual(TEXT("Current=MainMenu"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::MainMenu));
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: EnterChapter + IsInChapterFlow
//   Boot → Loading → MainMenu → Loading → InChapter
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameFlowEnterChapterTest,
	"DaMou.Core.GameFlow.EnterChapter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameFlowEnterChapterTest::RunTest(const FString& Parameters)
{
	using namespace DaMouGameFlowTests;

	FDaMouGameFlowStateMachine SM;
	SM.Start(nullptr);
	SM.GoToLoading();
	SM.GoToMainMenu();
	SM.GoToLoading();
	TestTrue(TEXT("Loading -> InChapter accepted"), SM.EnterChapter());
	TestEqual(TEXT("Current=InChapter"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::InChapter));
	TestTrue(TEXT("IsInChapterFlow=true"), SM.IsInChapterFlow());
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Pause / Resume，Paused 仍属 InChapterFlow
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameFlowPauseResumeTest,
	"DaMou.Core.GameFlow.PauseResume",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameFlowPauseResumeTest::RunTest(const FString& Parameters)
{
	using namespace DaMouGameFlowTests;

	FDaMouGameFlowStateMachine SM;
	SM.Start(nullptr);
	SM.GoToLoading();
	SM.EnterChapter();
	TestEqual(TEXT("Current=InChapter"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::InChapter));

	TestTrue(TEXT("InChapter -> Paused accepted"), SM.Pause());
	TestEqual(TEXT("Current=Paused"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::Paused));
	TestTrue(TEXT("Paused still counts as InChapterFlow"), SM.IsInChapterFlow());

	TestTrue(TEXT("Paused -> InChapter accepted"), SM.Resume());
	TestEqual(TEXT("Current=InChapter again"),
		AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::InChapter));
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 非法转换被拒绝
//   - Boot -> MainMenu（必须经 Loading）
//   - Paused -> Quitting（必须先 Resume 或回 Loading）
//   - MainMenu -> InChapter（必须经 Loading）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameFlowIllegalTransitionTest,
	"DaMou.Core.GameFlow.IllegalTransition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameFlowIllegalTransitionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouGameFlowTests;

	// Boot -> MainMenu 拒绝
	{
		FDaMouGameFlowStateMachine SM;
		SM.Start(nullptr);
		TestFalse(TEXT("Boot -> MainMenu rejected"), SM.GoToMainMenu());
		TestEqual(TEXT("Still in Boot"),
			AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::Boot));
	}

	// MainMenu -> InChapter 拒绝
	{
		FDaMouGameFlowStateMachine SM;
		SM.Start(nullptr);
		SM.GoToLoading();
		SM.GoToMainMenu();
		TestFalse(TEXT("MainMenu -> InChapter rejected"), SM.EnterChapter());
		TestEqual(TEXT("Still in MainMenu"),
			AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::MainMenu));
	}

	// Paused -> Quitting 拒绝
	{
		FDaMouGameFlowStateMachine SM;
		SM.Start(nullptr);
		SM.GoToLoading();
		SM.EnterChapter();
		SM.Pause();
		TestFalse(TEXT("Paused -> Quitting rejected"), SM.Quit());
		TestEqual(TEXT("Still in Paused"),
			AsInt(SM.GetCurrentState()), AsInt(EDaMouGameFlowState::Paused));
	}

	return true;
}
