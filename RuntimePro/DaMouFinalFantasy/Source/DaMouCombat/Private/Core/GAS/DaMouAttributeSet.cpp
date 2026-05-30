// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/DaMouAttributeSet.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Foundation/DaMouLog.h"
#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UDaMouAttributeSet::UDaMouAttributeSet()
{
	// 默认初始值。最终值由 GE/DataTable 注入；这里只保证 NewObject 时
	// 不出现 0 血或 nan。
	InitHealth(100.f);
	InitMaxHealth(100.f);
	InitAttackPower(10.f);
	InitDefense(0.f);
	InitCritRate(0.f);          // 默认不暴击；未来由装备/职业 GE 加成
	InitCritMultiplier(1.5f);   // 暴击时 1.5x；ADR-0007 范围 [1, 5]
}

void UDaMouAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	if (Attribute == GetHealthAttribute())
	{
		const float Clamped = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
		if (!FMath::IsNearlyEqual(Clamped, NewValue))
		{
			UE_LOG(LogDaMouDamage, Verbose,
				TEXT("Health clamped %f -> %f (Max=%f)"), NewValue, Clamped, GetMaxHealth());
		}
		NewValue = Clamped;
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		// MaxHealth 不允许 ≤ 0
		NewValue = FMath::Max(NewValue, 1.f);
	}
	else if (Attribute == GetAttackPowerAttribute() ||
	         Attribute == GetDefenseAttribute())
	{
		// 攻击/防御不允许负值
		NewValue = FMath::Max(NewValue, 0.f);
	}
	else if (Attribute == GetCritRateAttribute())
	{
		// 暴击率 [0, 1]（ADR-0007 §暴击系统）
		NewValue = FMath::Clamp(NewValue, 0.f, 1.f);
	}
	else if (Attribute == GetCritMultiplierAttribute())
	{
		// 暴击倍率 [1, 5]（ADR-0007 §暴击系统）
		NewValue = FMath::Clamp(NewValue, 1.f, 5.f);
	}
}

void UDaMouAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	// ADR-0014 §7：Meta Attribute → 真实属性的转换桥。
	// Execution AddOutputModifier 把伤害累加到 IncomingDamage；这里读出 → 扣 Health → 归零。
	if (Data.EvaluatedData.Attribute == GetIncomingDamageAttribute())
	{
		const float LocalDamage = GetIncomingDamage();
		SetIncomingDamage(0.f);  // 先归零，防止累积或被其他逻辑读到旧值

		if (LocalDamage > 0.f)
		{
			const float OldHealth = GetHealth();
			// SetHealth 走 PreAttributeChange，自动 clamp 到 [0, MaxHealth]
			SetHealth(OldHealth - LocalDamage);
			UE_LOG(LogDaMouDamage, Log,
				TEXT("Damage applied: %.1f, Health %.1f -> %.1f"),
				LocalDamage, OldHealth, GetHealth());

			// 路由到 Owner Character 广播 OnDamageTaken / OnDied。
			// GetOwningActor() 是 ASC 的 OwnerActor（CharacterBase 构造器把 OwnerActor==self），
			// 转 ADaMouCharacterBase 失败也无碍 — 非 Character 载体不广播事件，伤害仍生效。
			if (ADaMouCharacterBase* OwnerChar = Cast<ADaMouCharacterBase>(GetOwningActor()))
			{
				AActor* Instigator = Data.EffectSpec.GetContext().GetOriginalInstigator();
				// 实际造成的伤害（被 clamp 后）= OldHealth - 现 Health
				const float ActualDamage = OldHealth - GetHealth();
				OwnerChar->NotifyDamageTaken(ActualDamage, GetHealth(), Instigator);
			}
		}
	}
}

void UDaMouAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, Health,         COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, MaxHealth,      COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, AttackPower,    COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, Defense,        COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, CritRate,       COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UDaMouAttributeSet, CritMultiplier, COND_None, REPNOTIFY_Always);
}

void UDaMouAttributeSet::OnRep_Health(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, Health, Old);
}

void UDaMouAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, MaxHealth, Old);
}

void UDaMouAttributeSet::OnRep_AttackPower(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, AttackPower, Old);
}

void UDaMouAttributeSet::OnRep_Defense(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, Defense, Old);
}

void UDaMouAttributeSet::OnRep_CritRate(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, CritRate, Old);
}

void UDaMouAttributeSet::OnRep_CritMultiplier(const FGameplayAttributeData& Old)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UDaMouAttributeSet, CritMultiplier, Old);
}
