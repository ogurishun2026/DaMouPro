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

	// 窗口打开时立即处理缓冲输入
	if (PendingParryInputTime > 0.f)
	{
		ProcessBufferedInput();
	}

	UE_LOG(LogDaMouCombat, Verbose, TEXT("Parry window opened at %.3fs"), WorldSeconds);
}

void UDaMouParryComponent::OnParryWindowClosed(float WorldSeconds)
{
	bWindowOpen  = false;
	WindowEndSec = WorldSeconds;

	// 窗口关闭时清空缓冲输入
	if (PendingParryInputTime > 0.f)
	{
		PendingParryInputTime = 0.f;
		if (UWorld* W = GetWorld())
		{
			W->GetTimerManager().ClearTimer(ParryBufferTimerHandle);
		}
	}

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

void UDaMouParryComponent::RefreshConsecutive(float NowSec)
{
	if (ConsecutiveCount <= 0) { return; }
	const float Elapsed = NowSec - LastSuccessTimeSec;
	if (Elapsed > ConsecutiveTimeoutSec)
	{
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("Parry consecutive RESET (elapsed=%.3f > timeout=%.3f, count was %d)"),
			Elapsed, ConsecutiveTimeoutSec, ConsecutiveCount);
		ConsecutiveCount = 0;
	}
}

void UDaMouParryComponent::SetStunned(bool bStunned)
{
	if (bIsStunned == bStunned) { return; }
	bIsStunned = bStunned;

	// 硬直开始时清空缓冲输入
	if (bIsStunned && PendingParryInputTime > 0.f)
	{
		PendingParryInputTime = 0.f;
		if (UWorld* W = GetWorld())
		{
			W->GetTimerManager().ClearTimer(ParryBufferTimerHandle);
		}
	}

	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Parry] %s SetStunned(%s)"),
		*GetOwner()->GetName(), bStunned ? TEXT("true") : TEXT("false"));
}

void UDaMouParryComponent::ProcessBufferedInput()
{
	if (PendingParryInputTime <= 0.f) { return; }

	float BufferedInputTime = PendingParryInputTime;
	PendingParryInputTime = 0.f;

	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(ParryBufferTimerHandle);
	}

	// 使用缓冲时间戳判定
	const bool bSuccess = EvaluateParry(BufferedInputTime, BufferedInputTime);
	if (bSuccess)
	{
		++ConsecutiveCount;
		LastSuccessTimeSec = BufferedInputTime;
		UE_LOG(LogDaMouCombat, Log,
			TEXT("Parry SUCCESS (buffered input=%.3f, consecutive=%d)"),
			BufferedInputTime, ConsecutiveCount);
		OnParrySuccess.Broadcast();
		OnConsecutiveBumped.Broadcast(ConsecutiveCount);
	}
	else
	{
		const int32 PrevCount = ConsecutiveCount;
		ConsecutiveCount = 0;
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("Parry FAILED (buffered input=%.3f, combo broken from %d)"),
			BufferedInputTime, PrevCount);
		OnParryFailed.Broadcast();
	}
}

void UDaMouParryComponent::OnParryInputStarted(float InputTimeSec, float NowSec)
{
	// 硬直期间忽略输入
	if (bIsStunned)
	{
		UE_LOG(LogDaMouCombat, Verbose, TEXT("Parry input ignored (stunned)"));
		return;
	}

	// 输入前先做一次超时刷新 — 避免上次成功后久未操作但 count 仍为 N 的情况
	RefreshConsecutive(NowSec);

	// 严苛模式：直接判定
	if (bStrictMode)
	{
		const bool bSuccess = EvaluateParry(InputTimeSec, NowSec);
		if (bSuccess)
		{
			++ConsecutiveCount;
			LastSuccessTimeSec = NowSec;
			UE_LOG(LogDaMouCombat, Log,
				TEXT("Parry SUCCESS (strict, input=%.3f now=%.3f, consecutive=%d)"),
				InputTimeSec, NowSec, ConsecutiveCount);
			OnParrySuccess.Broadcast();
			OnConsecutiveBumped.Broadcast(ConsecutiveCount);
		}
		else
		{
			const int32 PrevCount = ConsecutiveCount;
			ConsecutiveCount = 0;
			UE_LOG(LogDaMouCombat, Verbose,
				TEXT("Parry FAILED (strict, input=%.3f now=%.3f, combo broken from %d)"),
				InputTimeSec, NowSec, PrevCount);
			OnParryFailed.Broadcast();
		}
		return;
	}

	// 非严苛模式：尝试立即判定，失败则缓冲
	const bool bImmediateSuccess = EvaluateParry(InputTimeSec, NowSec);
	if (bImmediateSuccess)
	{
		++ConsecutiveCount;
		LastSuccessTimeSec = NowSec;
		UE_LOG(LogDaMouCombat, Log,
			TEXT("Parry SUCCESS (immediate, input=%.3f now=%.3f, consecutive=%d)"),
			InputTimeSec, NowSec, ConsecutiveCount);
		OnParrySuccess.Broadcast();
		OnConsecutiveBumped.Broadcast(ConsecutiveCount);
	}
	else
	{
		// 缓冲输入，等待窗口打开
		if (PendingParryInputTime <= 0.f)
		{
			PendingParryInputTime = InputTimeSec;
			if (UWorld* W = GetWorld())
			{
				W->GetTimerManager().SetTimer(
					ParryBufferTimerHandle,
					this,
					&UDaMouParryComponent::ProcessBufferedInput,
					BufferDurationSec,
					false);
			}
			UE_LOG(LogDaMouCombat, Verbose,
				TEXT("Parry input buffered (input=%.3f, buffer=%.3fs)"),
				InputTimeSec, BufferDurationSec);
		}
		else
		{
			// 已有待处理输入，忽略新输入（只处理第一次）
			UE_LOG(LogDaMouCombat, Verbose,
				TEXT("Parry input ignored (already has pending input)"));
		}
	}
}
