// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "GameplayEffect.h"
#include "GameplayEffectTypes.h"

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

	// Montage 占位：派生蓝图配 AM_xxx 后异步播放；当前 nullptr 直接跳过，
	// 不阻塞伤害链路（伤害是 instant，不依赖 montage notify 时机）。
	// 未来加帧判定时改造为：在 AnimNotify 通过 GameplayEvent 触发本 ability 内部
	// AbilityTask_WaitGameplayEvent，然后才 Apply DamageGE。
	if (MontageToPlay && ActorInfo && ActorInfo->AvatarActor.IsValid())
	{
		if (UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, MontageToPlay, /*Rate=*/1.f))
		{
			Task->ReadyForActivation();
		}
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

	// 触发受击 GameplayCue（ADR-0014 §VFX/Audio 占位）。
	// 走 Target.ASC 而不是 Source.ASC：Cue 表现挂在被击者身上（粒子/震屏/音效）。
	// 当前阶段：无蓝图 Cue Notify 资产；ADaMouCharacterBase 实现 IGameplayCueInterface
	// 接收 + UE_LOG 占位，未来美术资产到位后无缝替换。
	{
		FGameplayCueParameters CueParams;
		CueParams.Instigator = GetAvatarActorFromActorInfo();
		CueParams.EffectCauser = GetAvatarActorFromActorInfo();
		CueParams.SourceObject = this;
		TargetASC->ExecuteGameplayCue(DaMouCombatTags::GameplayCue_Damage_Hit, CueParams);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/false);
}
