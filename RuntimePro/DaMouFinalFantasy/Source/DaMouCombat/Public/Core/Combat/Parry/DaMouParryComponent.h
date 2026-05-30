// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DaMouParryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouParrySuccessSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouParryFailedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDaMouConsecutiveBumpedSignature, int32, NewCount);

/**
 * 弹反组件（Story-003）。
 *
 * 职责：持窗口状态 + 收 AnimNotify / 输入两端事件 + 判定 + 广播结果。
 * 不持帧判定逻辑（在 DaMouCore Foundation/DaMouParryJudgment.h 纯函数）。
 *
 * 设计权衡（ADR-0003 §Decision + Story-003 ACR）：
 *   - **不缓冲弹反输入**：ETriggerEvent::Started 触发 OnParryInputStarted，
 *     直接调纯函数判定，结果立即广播。Buffer 缓冲只用于"普攻 50ms / 闪避 83ms"。
 *   - **严苛模式开关 bStrictMode**：true 时 BufferWindowMs=0，输入必须在窗口内
 *     且零延迟；false 时允许 83ms 缓冲，但本组件当前不持 InputTime 队列，
 *     缓冲场景由调用方（未来 Input Buffer State Machine）注入 InputTime。
 *   - **窗口状态由外部驱动**：AnimNotify NotifyBegin → OnParryWindowOpened，
 *     NotifyEnd → OnParryWindowClosed。本组件不监听 AnimInstance 自动接 Notify
 *     （那是 Story-004 / ADR-0003 美术资产层的事）。
 *
 * 暴露入口：
 *   - OnParryWindowOpened(WorldSeconds)   ← AnimNotify
 *   - OnParryWindowClosed(WorldSeconds)   ← AnimNotify
 *   - OnParryInputStarted(InputTimeSec)   ← ETriggerEvent::Started（外部传时间戳避免 Tick）
 *   - EvaluateParry(InputTimeSec, NowSec) → bool（测试可独立调，不依赖 World）
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouParryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouParryComponent();

	/**
	 * 严苛模式：true=不缓冲（BufferMs=0），false=83ms 缓冲。
	 * 默认严苛，符合 ADR-0003 §Decision "弹反输入不经过 Input Buffer"。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Parry")
	bool bStrictMode = true;

	/**
	 * 弹反缓冲时长（83ms，ADR-0003 §Buffer）。
	 * 仅在 bStrictMode=false 时使用。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Parry", meta = (ClampMin = "0"))
	float BufferDurationSec = 0.083f;

	//~ 窗口生命周期（由 AnimNotify 调用，传入 World->GetTimeSeconds）
	UFUNCTION(BlueprintCallable, Category = "DaMou|Parry")
	void OnParryWindowOpened(float WorldSeconds);

	UFUNCTION(BlueprintCallable, Category = "DaMou|Parry")
	void OnParryWindowClosed(float WorldSeconds);

	//~ 输入入口（由 EnhancedInput Started 调用）
	UFUNCTION(BlueprintCallable, Category = "DaMou|Parry")
	void OnParryInputStarted(float InputTimeSec, float NowSec);

	/**
	 * 设置硬直状态（Story-005 Input Integration）。
	 * 硬直期间忽略弹反输入。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Parry")
	void SetStunned(bool bStunned);

	/** 获取当前是否处于硬直状态 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Parry")
	bool IsStunned() const { return bIsStunned; }

	/**
	 * 纯逻辑入口（测试 + 业务复用）：返回是否判定为弹反成功。
	 * 不广播事件，不修改状态；让 OnParryInputStarted 处理广播。
	 *
	 * Invariant：bWindowOpen=true 时 WindowEndSec 是 FLT_MAX 哨兵（窗口尚未关闭，
	 * 真正的 End 由 NotifyEnd 回填）。所以 IsInParryWindow 在窗口开启期间
	 * 永远以 InputTime >= Start 通过；NowSec 参数仅用于缓冲判定。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Parry")
	bool EvaluateParry(float InputTimeSec, float NowSec) const;

	/** 当前窗口是否开启（由 NotifyBegin/NotifyEnd 切换） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Parry")
	bool IsParryWindowOpen() const { return bWindowOpen; }

	/** 暴露最后一次窗口边界（调试/UI 用） */
	float GetWindowStartTime() const { return WindowStartSec; }
	float GetWindowEndTime() const   { return WindowEndSec; }

	UPROPERTY(BlueprintAssignable, Category = "DaMou|Parry")
	FDaMouParrySuccessSignature OnParrySuccess;

	UPROPERTY(BlueprintAssignable, Category = "DaMou|Parry")
	FDaMouParryFailedSignature OnParryFailed;

	/**
	 * 连续弹反计数（combat-parry-system Story-003）。
	 *
	 * 每次成功弹反 +1；以下情况 reset 为 0：
	 *   - 一次 OnParryInputStarted 失败（窗口外按键打断 combo）
	 *   - 距上次成功超过 ConsecutiveTimeoutSec（默认 3s）— 由调用方在新 input 前
	 *     调 RefreshConsecutive(NowSec) 触发检查，或 OnParryInputStarted 内部自动检查
	 *
	 * 成功后广播 OnConsecutiveBumped(NewCount)；reset 不广播（避免噪音）。
	 *
	 * **LastSuccessTimeSec 在失败 reset 后保留旧值**（有意设计）：
	 * 失败时只清零 ConsecutiveCount，不动 LastSuccessTimeSec。这是安全的因为
	 * RefreshConsecutive 有 count<=0 early-return，count 为 0 时不会读
	 * LastSuccessTimeSec；下次成功更新 LastSuccessTimeSec 到新时刻，超时窗口
	 * 从新成功时刻重新计算。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Parry|Consecutive", meta = (ClampMin = "0.1"))
	float ConsecutiveTimeoutSec = 3.f;

	UPROPERTY(BlueprintAssignable, Category = "DaMou|Parry|Consecutive")
	FDaMouConsecutiveBumpedSignature OnConsecutiveBumped;

	UFUNCTION(BlueprintPure, Category = "DaMou|Parry|Consecutive")
	int32 GetConsecutiveCount() const { return ConsecutiveCount; }

	/** 取上一次成功的时间戳（调试用；从未成功返回 -FLT_MAX 哨兵） */
	float GetLastSuccessTime() const { return LastSuccessTimeSec; }

	/**
	 * 主动刷新连续计数：若 Now 距 LastSuccessTimeSec 超过 ConsecutiveTimeoutSec，
	 * reset 为 0；否则不动。供调用方在 input 前提前检查（UI 显示连击数等）。
	 * OnParryInputStarted 内部也会先调一次。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Parry|Consecutive")
	void RefreshConsecutive(float NowSec);

private:
	bool  bWindowOpen   = false;
	// 默认 -FLT_MAX：从未开启过窗口时 IsInParryWindow 必假（避免 World 早期
	// time≈0 与默认 0 冲突造成误判，audit M-2 同类问题）。
	float WindowStartSec = -TNumericLimits<float>::Max();
	float WindowEndSec   = -TNumericLimits<float>::Max();

	int32 ConsecutiveCount    = 0;
	float LastSuccessTimeSec  = -TNumericLimits<float>::Max();

	/** 是否处于硬直状态（硬直期间忽略弹反输入） */
	UPROPERTY()
	bool bIsStunned = false;

	/** 缓冲的弹反输入时间戳（PendingParryInput > 0 表示有待处理） */
	float PendingParryInputTime = 0.f;

	/** 弹反缓冲 Timer Handle */
	FTimerHandle ParryBufferTimerHandle;

	/** 处理缓冲的弹反输入（由 Timer 或窗口打开时调用） */
	void ProcessBufferedInput();
};
