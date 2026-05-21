// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"

UDaMouAbility_Attack::UDaMouAbility_Attack()
{
	// ADR-0014 §6 单机：LocalOnly + InstancedPerActor。
	// InstancedPerActor 允许蓝图派生 override 行为并持有跨帧状态（AbilityTask）。
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

UAbilitySystemComponent* UDaMouAbility_Attack::GetAttackTargetASC(const FGameplayEventData* TriggerEventData) const
{
	if (!TriggerEventData || !TriggerEventData->Target)
	{
		return nullptr;
	}
	// EventData.Target 是 const AActor*；走 IAbilitySystemInterface 拿 ASC。
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TriggerEventData->Target.Get()));
}

void UDaMouAbility_Attack::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/true);
		return;
	}

	UAbilitySystemComponent* TargetASC = GetAttackTargetASC(TriggerEventData);
	if (!TargetASC || !DamageEffectClass)
	{
		// 无目标 / 无 GE class 是失败路径，不是正常结束 —— 走 Cancelled 让上层
		// OnAbilityCancelled 监听（反馈动画、输入 buffer 清理）能收到正确信号。
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("Ability_Attack: cancel (TargetASC=%s, DamageEffectClass=%s)"),
			TargetASC ? TEXT("ok") : TEXT("null"),
			DamageEffectClass ? TEXT("ok") : TEXT("null"));
		EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/true);
		return;
	}

	FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(DamageEffectClass, GetAbilityLevel(Handle, ActorInfo));
	if (!SpecHandle.IsValid())
	{
		UE_LOG(LogDaMouCombat, Warning, TEXT("Ability_Attack: MakeOutgoingGameplayEffectSpec returned invalid handle"));
		EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/true);
		return;
	}

	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		SpecHandle, DaMouCombatTags::Damage_Base, BaseDamage);

	TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());

	EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/false);
}
