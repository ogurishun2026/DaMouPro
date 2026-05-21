// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Foundation/DaMouParryJudgment.h"

// Story-003 Parry Buffer + Judgment：纯函数 4 条 AC。

namespace
{
	// 1 帧 @60fps 容差
	static constexpr float OneFrame = 1.0f / 60.f;
}

//-----------------------------------------------------------------------------
// AC-1: 弹反窗口首帧判定成功；窗口前 1 帧失败
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryWindowFirstFrameTest,
	"DaMou.Input.Story003.WindowFirstFrame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryWindowFirstFrameTest::RunTest(const FString& Parameters)
{
	const float Start = 1.000f;
	const float End   = 1.100f;

	// 首帧 = Start：通过（>=）
	TestTrue(TEXT("AC-1 首帧 == WindowStart 通过"),
		DaMouParryJudgment::IsInParryWindow(Start, Start, End));

	// 窗口前 1 帧：失败
	TestFalse(TEXT("AC-1 窗口前 1 帧失败"),
		DaMouParryJudgment::IsInParryWindow(Start - OneFrame, Start, End));

	// 显著早于：失败
	TestFalse(TEXT("AC-1 显著早于 0.5s 失败"),
		DaMouParryJudgment::IsInParryWindow(0.5f, Start, End));
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 弹反窗口末帧判定成功；窗口后超过容差失败
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryWindowLastFrameTest,
	"DaMou.Input.Story003.WindowLastFrame",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryWindowLastFrameTest::RunTest(const FString& Parameters)
{
	const float Start = 1.000f;
	const float End   = 1.100f;

	// 末帧 = End：通过（<=）
	TestTrue(TEXT("AC-2 末帧 == WindowEnd 通过"),
		DaMouParryJudgment::IsInParryWindow(End, Start, End));

	// End + 1 帧容差内：通过（ADR-0003 §Decision）
	TestTrue(TEXT("AC-2 末帧 + 1 帧容差通过"),
		DaMouParryJudgment::IsInParryWindow(End + OneFrame * 0.99f, Start, End));

	// 超过容差：失败
	TestFalse(TEXT("AC-2 末帧 + 2 帧失败"),
		DaMouParryJudgment::IsInParryWindow(End + OneFrame * 2.f, Start, End));
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 弹反严苛模式不缓冲
//   BufferMs=0 → 任何 InputTime != NowSec 都不缓冲
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryStrictNoBufferTest,
	"DaMou.Input.Story003.StrictModeNoBuffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryStrictNoBufferTest::RunTest(const FString& Parameters)
{
	const float Now = 2.000f;

	// 严苛 BufferMs=0：input 0.05s 前 → 失败
	TestFalse(TEXT("AC-3 严苛模式 50ms 前 input 不缓冲"),
		DaMouParryJudgment::IsBuffered(Now, Now - 0.050f, /*BufferMs=*/0.f));

	// 同一时刻：(Now - Input) * 1000 = 0 < 0 false（边界）
	TestFalse(TEXT("AC-3 严苛模式同时刻 input 不缓冲（0 < 0 = false）"),
		DaMouParryJudgment::IsBuffered(Now, Now, /*BufferMs=*/0.f));

	// 时钟回拨保护：Input 在未来 → 失败
	TestFalse(TEXT("AC-3 来自未来的 input 拒绝"),
		DaMouParryJudgment::IsBuffered(Now, Now + 0.050f, /*BufferMs=*/100.f));
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 帧率独立性 — 时间戳判定与 deltaTime 无关
//   30fps (33ms/frame) 和 60fps (16.7ms/frame) 在同一时间戳下结果一致
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryFrameRateIndependenceTest,
	"DaMou.Input.Story003.FrameRateIndependence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryFrameRateIndependenceTest::RunTest(const FString& Parameters)
{
	const float Start = 1.000f;
	const float End   = 1.100f;

	// 同一 InputTime 在 30fps / 60fps 下都是 1.050f → 都在窗口内
	TestTrue(TEXT("AC-4 InputTime=1.050s 在 60fps 视角下命中"),
		DaMouParryJudgment::IsInParryWindow(1.050f, Start, End));
	TestTrue(TEXT("AC-4 InputTime=1.050s 在 30fps 视角下也命中（时间戳一致）"),
		DaMouParryJudgment::IsInParryWindow(1.050f, Start, End));

	// Buffer 弹反 83ms 窗口同样独立于 deltaTime
	const float Now = 2.000f;
	TestTrue(TEXT("AC-4 80ms 前 input 在 83ms 缓冲内"),
		DaMouParryJudgment::IsBuffered(Now, Now - 0.080f, DaMouParryJudgment::ParryBufferLenientMs));
	TestFalse(TEXT("AC-4 90ms 前 input 超出 83ms 缓冲"),
		DaMouParryJudgment::IsBuffered(Now, Now - 0.090f, DaMouParryJudgment::ParryBufferLenientMs));
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 边界防御 — 颠倒窗口（End < Start）视为无效
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryWindowDefensiveTest,
	"DaMou.Input.Story003.WindowDefensive",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryWindowDefensiveTest::RunTest(const FString& Parameters)
{
	// 颠倒：End=1.0 < Start=2.0 → 永远 false
	TestFalse(TEXT("AC-5 End < Start 视为无效窗口"),
		DaMouParryJudgment::IsInParryWindow(1.5f, /*Start=*/2.0f, /*End=*/1.0f));

	// 零长度窗口（瞬时）：仍可在 Start==End 时刻命中
	TestTrue(TEXT("AC-5 瞬时窗口在精确时刻命中"),
		DaMouParryJudgment::IsInParryWindow(1.0f, 1.0f, 1.0f));
	return true;
}
