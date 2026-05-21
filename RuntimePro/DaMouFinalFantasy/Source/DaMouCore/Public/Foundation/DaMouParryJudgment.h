// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

/**
 * 弹反时序判定纯函数（Story-003 / ADR-0003 §Decision）。
 *
 * Foundation 层无状态判定 — 不依赖 World、UWorld、Tick 或 GAS。
 * 输入"现在的时间戳 + 窗口边界 + 容差"，输出 bool。
 *
 * 帧率独立性：所有时间戳基于 `World->GetTimeSeconds()`（秒），
 * 调用方注入；纯函数不持有时钟。
 */
namespace DaMouParryJudgment
{
	/** ADR-0003 §Decision：窗口判定 + 1 帧容差（@60fps = 16.7ms）。 */
	static constexpr float WindowEndTolerance = 1.0f / 60.f;

	/** Story-003 ACR：弹反/闪避缓冲窗口 83ms（5 帧 @60fps）。严苛模式 = 0。 */
	static constexpr float ParryBufferLenientMs = 83.f;
	static constexpr float ParryBufferStrictMs  = 0.f;

	/**
	 * 判定输入时间戳是否落入弹反窗口（含末尾 1 帧容差）。
	 *
	 * GIVEN ParryWindowStart=t0 / ParryWindowEnd=t1，WHEN InputTime=tin
	 *   返回 t0 <= tin <= t1 + WindowEndTolerance
	 *
	 * 边界（Story-003 AC-1/AC-2）：
	 *   - 首帧 t0 → 通过（>=）
	 *   - 末帧 t1 → 通过（<=）
	 *   - 窗口开始前 1 帧（< t0）→ 失败
	 *   - 窗口结束后超过容差 → 失败
	 *
	 * 输入：
	 *   bWindowOpen 由 AnimNotify NotifyBegin/NotifyEnd 切换；本函数只看时间戳本身。
	 */
	DAMOUCORE_API bool IsInParryWindow(
		float InputTimeSec,
		float WindowStartSec,
		float WindowEndSec);

	/**
	 * 缓冲判定（Story-003 §Implementation Notes "缓冲时间判断公式"）。
	 *
	 *   IF NowSec < InputTimeSec → return false（拒绝来自"未来"的输入，保护 fuzz / 时钟回拨）
	 *   ELSE return (NowSec - InputTimeSec) * 1000 < BufferWindowMs
	 *
	 * 弹反严苛模式 BufferWindowMs=0 → 任何 InputTime 早于 NowSec 都失败（不缓冲）。
	 */
	DAMOUCORE_API bool IsBuffered(
		float NowSec,
		float InputTimeSec,
		float BufferWindowMs);
}
