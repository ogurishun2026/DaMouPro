// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "Foundation/DaMouLog.h"

UDaMouStanceSystemComponent::UDaMouStanceSystemComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bIsInCombat = false;
	bIsStunned = false;
}

void UDaMouStanceSystemComponent::BeginPlay()
{
	Super::BeginPlay();

	// 初始化架势状态（ADR-0009 §State Calculation）
	State = CalculateState(Value);
	UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s initialized: Value=%.1f, State=%d"),
		*GetOwner()->GetName(), Value, static_cast<int32>(State));
}

void UDaMouStanceSystemComponent::ApplyStanceChange(float Change)
{
	float PrevValue = Value;
	EDaMouStanceState PrevState = State;

	// Clamp 到 [0, 100]
	Value = FMath::Clamp(Value + Change, 0.f, 100.f);

	// 计算新状态
	EDaMouStanceState NewState = CalculateState(Value);

	// 状态变化时更新倍率 + 广播
	if (NewState != State)
	{
		State = NewState;

		// 更新恢复倍率（ADR-0009 §Recovery Multiplier）
		switch (State)
		{
		case EDaMouStanceState::High: RecoveryMultiplier = 0.5f; break;
		case EDaMouStanceState::Mid:  RecoveryMultiplier = 1.0f; break;
		case EDaMouStanceState::Low:   RecoveryMultiplier = 1.5f; break;
		}

		OnStanceStateChanged.Broadcast(State);
	}

	// 通知 UI 更新架势条显示
	OnStanceValueChanged.Broadcast(Value, Change);

	UE_LOG(LogDaMouStance, Verbose,
		TEXT("[Stance] %s ApplyStanceChange(%.1f): %.1f -> %.1f, State %d -> %d"),
		*GetOwner()->GetName(), Change, PrevValue, Value,
		static_cast<int32>(PrevState), static_cast<int32>(State));
}

void UDaMouStanceSystemComponent::SetStanceValue(float NewValue)
{
	float PrevValue = Value;
	Value = FMath::Clamp(NewValue, 0.f, 100.f);

	EDaMouStanceState NewState = CalculateState(Value);
	if (NewState != State)
	{
		State = NewState;
		OnStanceStateChanged.Broadcast(State);
	}

	UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s SetStanceValue: %.1f -> %.1f"),
		*GetOwner()->GetName(), PrevValue, Value);
}

bool UDaMouStanceSystemComponent::IsCounterPossible(float EnemyStance) const
{
	// Counter 条件：自己架势 >= 70 且 敌人架势 <= 30
	return Value >= 70.f && EnemyStance <= 30.f;
}

FText UDaMouStanceSystemComponent::GetStanceStateDisplayName() const
{
	switch (State)
	{
	case EDaMouStanceState::High: return FText::FromString(TEXT("攻势"));
	case EDaMouStanceState::Mid:  return FText::FromString(TEXT("均衡"));
	case EDaMouStanceState::Low:   return FText::FromString(TEXT("守势"));
	}
	return FText::FromString(TEXT("未知"));
}

void UDaMouStanceSystemComponent::SetInCombat(bool bInCombat)
{
	if (bIsInCombat == bInCombat) { return; }
	bIsInCombat = bInCombat;
	UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s SetInCombat(%s)"),
		*GetOwner()->GetName(), bInCombat ? TEXT("true") : TEXT("false"));
}

void UDaMouStanceSystemComponent::SetStunned(bool bStunned)
{
	if (bIsStunned == bStunned) { return; }
	bIsStunned = bStunned;
	UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s SetStunned(%s)"),
		*GetOwner()->GetName(), bStunned ? TEXT("true") : TEXT("false"));
}

void UDaMouStanceSystemComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 硬直状态不恢复
	if (bIsStunned)
	{
		return;
	}

	// 计算架势恢复量
	float Regen = 0.f;

	if (bIsInCombat)
	{
		// 战斗状态：base_regen × state_multiplier × (1.0 - level_penalty)
		// level_penalty = 0.3 if Value >= 70 else 0.0
		float LevelPenalty = (Value >= 70.f) ? 0.3f : 0.f;
		Regen = RecoveryRate * RecoveryMultiplier * (1.f - LevelPenalty) * DeltaTime;
	}
	else
	{
		// 脱战状态：base_regen × 3.0 × deltaTime
		Regen = RecoveryRate * OutOfCombatRecoveryMultiplier * DeltaTime;
	}

	if (Regen > 0.f)
	{
		ApplyStanceChange(Regen);
	}
}

EDaMouStanceState UDaMouStanceSystemComponent::CalculateState(float StanceValue) const
{
	if (StanceValue >= 70.f) return EDaMouStanceState::High;
	if (StanceValue >= 30.f) return EDaMouStanceState::Mid;
	return EDaMouStanceState::Low;
}

void UDaMouStanceSystemComponent::OnParrySuccess(float EnemyStance)
{
	// Counter 条件：自己架势 >= 70 且 敌人架势 <= 30
	if (Value >= 70.f && EnemyStance <= 30.f)
	{
		// Counter 触发：架势+25（上限100），广播 Counter 事件
		ApplyStanceChange(25.f);
		OnCounterTriggered.Broadcast();
		UE_LOG(LogDaMouStance, Log, TEXT("[Stance] %s Counter triggered! Value=%.1f, EnemyStance=%.1f"),
			*GetOwner()->GetName(), Value, EnemyStance);
	}
	else
	{
		// 普通弹反成功：架势+15
		ApplyStanceChange(15.f);
		UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s Parry success (normal). Value=%.1f"),
			*GetOwner()->GetName(), Value);
	}
}

void UDaMouStanceSystemComponent::OnParryFailed()
{
	// 弹反失败：架势-10（ADR-0009 §Parry Failed）
	ApplyStanceChange(-10.f);
	UE_LOG(LogDaMouStance, Verbose, TEXT("[Stance] %s Parry failed. Value=%.1f"),
		*GetOwner()->GetName(), Value);
}

float UDaMouStanceSystemComponent::GetStanceDamageModifier() const
{
	switch (State)
	{
	case EDaMouStanceState::High: return 1.20f;  // 攻势+20%
	case EDaMouStanceState::Mid:  return 1.00f;  // 均衡无修正
	case EDaMouStanceState::Low:   return 0.90f;  // 守势-10%
	}
	return 1.0f;
}

float UDaMouStanceSystemComponent::GetFinalDamage(float BaseDamage) const
{
	return BaseDamage * GetStanceDamageModifier();
}
