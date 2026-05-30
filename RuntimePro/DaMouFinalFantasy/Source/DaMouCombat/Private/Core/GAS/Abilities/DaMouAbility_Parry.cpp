// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Abilities/DaMouAbility_Parry.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"

UDaMouAbility_Parry::UDaMouAbility_Parry()
{
	InstancingPolicy   = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;
}

UAbilitySystemComponent* UDaMouAbility_Parry::GetCounterAttackTargetASC(const FGameplayEventData* TriggerEventData) const
{
	if (!TriggerEventData || !TriggerEventData->Target) { return nullptr; }
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TriggerEventData->Target.Get()));
}

void UDaMouAbility_Parry::ActivateAbility(
	const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, /*bWasCancelled=*/true);
		return;
	}

	// 1) 查 ParryComponent + 窗口判定
	AActor* Avatar = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UDaMouParryComponent* ParryComp = Avatar ? Avatar->FindComponentByClass<UDaMouParryComponent>() : nullptr;

	const float NowSec = (Avatar && Avatar->GetWorld()) ? Avatar->GetWorld()->GetTimeSeconds() : 0.f;

	bool bWindowHit = true;  // bRequireParryWindow=false 时直接放行
	if (bRequireParryWindow)
	{
		if (!ParryComp)
		{
			UE_LOG(LogDaMouCombat, Verbose,
				TEXT("Ability_Parry: no UDaMouParryComponent on %s — cancel"),
				Avatar ? *Avatar->GetName() : TEXT("null avatar"));
			EndAbility(Handle, ActorInfo, ActivationInfo, false, /*bWasCancelled=*/true);
			return;
		}
		bWindowHit = ParryComp->EvaluateParry(NowSec, NowSec);
	}

	if (!bWindowHit)
	{
		UE_LOG(LogDaMouCombat, Verbose, TEXT("Ability_Parry: outside window — cancel"));
		EndAbility(Handle, ActorInfo, ActivationInfo, false, /*bWasCancelled=*/true);
		return;
	}

	// Parry 命中窗口才播 Montage（与 Attack 不同：Attack 一律播）
	if (ParrySuccessMontage && Avatar)
	{
		if (UAbilityTask_PlayMontageAndWait* Task = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, ParrySuccessMontage, /*Rate=*/1.f))
		{
			Task->ReadyForActivation();
		}
	}

	// 2) Apply 反击 GE（如果 Target 和 GE class 都齐全）
	UAbilitySystemComponent* TargetASC = GetCounterAttackTargetASC(TriggerEventData);
	if (TargetASC && CounterDamageEffectClass)
	{
		FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(
			CounterDamageEffectClass, GetAbilityLevel(Handle, ActorInfo));
		if (SpecHandle.IsValid())
		{
			UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
				SpecHandle, DaMouCombatTags::Damage_Base, CounterBaseDamage);
			UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
				SpecHandle, DaMouCombatTags::Damage_ParryMultiplier, ParryMultiplier);

			TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
		}
	}
	else
	{
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("Ability_Parry: window hit but skip apply (TargetASC=%s, GE=%s)"),
			TargetASC ? TEXT("ok") : TEXT("null"),
			CounterDamageEffectClass ? TEXT("ok") : TEXT("null"));
	}

	// 3) 通知 ParryComponent 窗口被命中（让 OnParrySuccess 多播也触发外部监听）
	if (ParryComp)
	{
		ParryComp->OnParryInputStarted(NowSec, NowSec);
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, /*bReplicateEndAbility=*/false, /*bWasCancelled=*/false);
}
