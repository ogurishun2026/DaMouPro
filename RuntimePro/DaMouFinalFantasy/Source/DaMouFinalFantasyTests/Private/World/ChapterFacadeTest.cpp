// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Feature/Facade/ChapterFacade.h"

// UChapterFacade（ADR-0012 §8）封装 FDaMouChapterStateMachine 的 BP API 验证。
// SM 自身行为已由 DaMou.World.Chapter.* 覆盖；这里只测 Facade 转发与查询。

namespace DaMouChapterFacadeTests
{
	struct FHarness
	{
		UChapterFacade* Facade = nullptr;

		bool Setup()
		{
			Facade = NewObject<UChapterFacade>();
			if (!Facade) { return false; }
			Facade->Initialize();
			return true;
		}

		void Teardown()
		{
			if (Facade && Facade->IsRunning()) { Facade->Shutdown(); }
			Facade = nullptr;
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: Initialize 后 IsRunning=true，初始状态名 = Chapter.Idle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterFacadeInitTest,
	"DaMou.World.ChapterFacade.Init",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterFacadeInitTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChapterFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestTrue(TEXT("AC-1 Initialize 后 IsRunning"), H.Facade->IsRunning());
	TestEqual(TEXT("AC-1 初始 = Chapter.Idle"),
		H.Facade->GetCurrentStateName(), FString(TEXT("Chapter.Idle")));
	TestFalse(TEXT("AC-1 IsActive=false"), H.Facade->IsActive());
	TestFalse(TEXT("AC-1 IsLoading=false"), H.Facade->IsLoading());
	TestFalse(TEXT("AC-1 IsCompleted=false"), H.Facade->IsCompleted());

	// Shutdown 前先验证 SM 状态切换的"非 running"路径
	H.Facade->Shutdown();
	TestFalse(TEXT("AC-1 Shutdown 后 IsRunning=false"), H.Facade->IsRunning());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 完整生命周期转发 BeginChapter → MarkActive → CompleteChapter → ReturnToIdle
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterFacadeLifecycleTest,
	"DaMou.World.ChapterFacade.Lifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterFacadeLifecycleTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChapterFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestTrue(TEXT("AC-2 BeginChapter"), H.Facade->BeginChapter());
	TestTrue(TEXT("AC-2 IsLoading"), H.Facade->IsLoading());

	TestTrue(TEXT("AC-2 MarkActive"), H.Facade->MarkActive());
	TestTrue(TEXT("AC-2 IsActive"), H.Facade->IsActive());
	TestFalse(TEXT("AC-2 不再 Loading"), H.Facade->IsLoading());

	TestTrue(TEXT("AC-2 CompleteChapter"), H.Facade->CompleteChapter());
	TestTrue(TEXT("AC-2 IsCompleted"), H.Facade->IsCompleted());

	TestTrue(TEXT("AC-2 ReturnToIdle"), H.Facade->ReturnToIdle());
	TestEqual(TEXT("AC-2 回到 Chapter.Idle"),
		H.Facade->GetCurrentStateName(), FString(TEXT("Chapter.Idle")));

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 非法转发被拒绝（Idle→Active 跳级、Active→Loading 倒退）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterFacadeIllegalTest,
	"DaMou.World.ChapterFacade.IllegalForward",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterFacadeIllegalTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChapterFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestFalse(TEXT("AC-3 Idle→Active 跳级被拒"), H.Facade->MarkActive());
	TestFalse(TEXT("AC-3 Idle→Completed 跳级被拒"), H.Facade->CompleteChapter());

	H.Facade->BeginChapter();
	H.Facade->MarkActive();
	TestFalse(TEXT("AC-3 Active→Loading 倒退被拒"),
		H.Facade->BeginChapter());  // BeginChapter 在 Active 时无对应转换

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: GetFacadeName 返回稳定名（与 ADR-0012 §子类约定一致）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouChapterFacadeNameTest,
	"DaMou.World.ChapterFacade.FacadeName",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouChapterFacadeNameTest::RunTest(const FString& Parameters)
{
	using namespace DaMouChapterFacadeTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }
	TestEqual(TEXT("AC-4 FacadeName == Chapter"),
		H.Facade->GetFacadeName(), FName(TEXT("Chapter")));
	H.Teardown();
	return true;
}
