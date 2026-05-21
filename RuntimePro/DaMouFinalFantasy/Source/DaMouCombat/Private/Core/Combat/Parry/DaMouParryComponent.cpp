// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Combat/Parry/DaMouParryComponent.h"
#include "Foundation/DaMouLog.h"
#include "Foundation/DaMouParryJudgment.h"

UDaMouParryComponent::UDaMouParryComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDaMouParryComponent::OnParryWindowOpened(float WorldSeconds)
{
	bWindowOpen    = true;
	WindowStartSec = WorldSeconds;
	// 哨兵：窗口开启期间 End 暂设为 +∞，让 EvaluateParry 在 bWindowOpen=true
	// 路径只看 Start。NotifyEnd 时才回填真正的 End。
	WindowEndSec   = TNumericLimits<float>::Max();
	UE_LOG(LogDaMouCombat, Verbose, TEXT("Parry window opened at %.3fs"), WorldSeconds);
}

void UDaMouParryComponent::OnParryWindowClosed(float WorldSeconds)
{
	bWindowOpen  = false;
	WindowEndSec = WorldSeconds;
	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("Parry window closed at %.3fs (duration=%.3fs)"),
		WorldSeconds, WorldSeconds - WindowStartSec);
}

bool UDaMouParryComponent::EvaluateParry(float InputTimeSec, float NowSec) const
{
	// 窗口判定：
	//   - bWindowOpen=true ：WindowEndSec 是 FLT_MAX 哨兵，任何 InputTime >= Start 都通过
	//   - bWindowOpen=false：用 NotifyEnd 记录的真实 WindowEndSec + 1帧容差
	if (DaMouParryJudgment::IsInParryWindow(InputTimeSec, WindowStartSec, WindowEndSec))
	{
		return true;
	}

	// 缓冲判定：严苛模式 BufferMs=0 → 必失败；非严苛允许 83ms 内重判一次窗口
	const float BufferMs = bStrictMode
		? DaMouParryJudgment::ParryBufferStrictMs
		: DaMouParryJudgment::ParryBufferLenientMs;

	if (BufferMs > 0.f &&
		DaMouParryJudgment::IsBuffered(NowSec, InputTimeSec, BufferMs) &&
		(bWindowOpen ||
		 DaMouParryJudgment::IsInParryWindow(NowSec, WindowStartSec, WindowEndSec)))
	{
		// 输入仍在缓冲窗口内 + 此刻窗口仍开（或刚刚开过的有效窗口内）
		return true;
	}

	return false;
}

void UDaMouParryComponent::OnParryInputStarted(float InputTimeSec, float NowSec)
{
	const bool bSuccess = EvaluateParry(InputTimeSec, NowSec);
	if (bSuccess)
	{
		UE_LOG(LogDaMouCombat, Log, TEXT("Parry SUCCESS (input=%.3f now=%.3f)"), InputTimeSec, NowSec);
		OnParrySuccess.Broadcast();
	}
	else
	{
		UE_LOG(LogDaMouCombat, Verbose, TEXT("Parry FAILED (input=%.3f now=%.3f window=[%.3f,%.3f] open=%d)"),
			InputTimeSec, NowSec, WindowStartSec, WindowEndSec, bWindowOpen ? 1 : 0);
		OnParryFailed.Broadcast();
	}
}
