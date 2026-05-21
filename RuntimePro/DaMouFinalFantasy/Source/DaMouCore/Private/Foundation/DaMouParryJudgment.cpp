// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Foundation/DaMouParryJudgment.h"

namespace DaMouParryJudgment
{
	bool IsInParryWindow(float InputTimeSec, float WindowStartSec, float WindowEndSec)
	{
		// 不要求 Start <= End（防御性）；若颠倒视为无效窗口
		if (WindowEndSec < WindowStartSec) { return false; }
		const float EffectiveEnd = WindowEndSec + WindowEndTolerance;
		return InputTimeSec >= WindowStartSec && InputTimeSec <= EffectiveEnd;
	}

	bool IsBuffered(float NowSec, float InputTimeSec, float BufferWindowMs)
	{
		// 拒绝"未来"输入：时钟回拨 / 测试 fuzz 安全保护
		if (NowSec < InputTimeSec) { return false; }
		// BufferWindowMs == 0 严苛模式：(Now - Input) * 1000 < 0 必假
		const float ElapsedMs = (NowSec - InputTimeSec) * 1000.f;
		return ElapsedMs < BufferWindowMs;
	}
}
