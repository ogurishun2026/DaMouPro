// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Combat/DaMouCombatComponent.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "Core/Audio/DaMouAudioSystemComponent.h"
#include "Foundation/DaMouLog.h"

UDaMouCombatComponent::UDaMouCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDaMouCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s initialized"), *GetOwner()->GetName());
}

void UDaMouCombatComponent::SetPlayerStance(UDaMouStanceSystemComponent* StanceComp)
{
	PlayerStance = StanceComp;
	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s PlayerStance set"), *GetOwner()->GetName());
}

void UDaMouCombatComponent::SetEnemyStance(UDaMouStanceSystemComponent* StanceComp)
{
	EnemyStance = StanceComp;
	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s EnemyStance set"), *GetOwner()->GetName());
}

void UDaMouCombatComponent::SetAudioSystem(UDaMouAudioSystemComponent* AudioComp)
{
	AudioSystem = AudioComp;
	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s AudioSystem set"), *GetOwner()->GetName());
}

void UDaMouCombatComponent::TriggerParrySuccess()
{
	if (!PlayerStance)
	{
		UE_LOG(LogDaMouCombat, Warning, TEXT("[Combat] %s TriggerParrySuccess: PlayerStance is null"), *GetOwner()->GetName());
		return;
	}

	float EnemyStanceValue = EnemyStance ? EnemyStance->GetStanceValue() : 0.f;

	// 检查 Counter 条件：自己架势>=70 且 敌人架势<=30
	if (PlayerStance->IsCounterPossible(EnemyStanceValue))
	{
		// Counter 成功：玩家架势+25
		PlayerStance->ApplyStanceChange(25.f);

		// 敌人架势-15（ADR-0009 §Counter Trigger）
		if (EnemyStance)
		{
			EnemyStance->ApplyStanceChange(-15.f);
		}

		// 广播 Counter 事件
		OnCounterTriggered.Broadcast();

		// 播放 Counter 专属音效 + 音乐静音（Story-006）
		if (AudioSystem)
		{
			AudioSystem->PlayParryCounterSound();
			AudioSystem->FadeOutMusic(1.5f);
		}

		UE_LOG(LogDaMouCombat, Log, TEXT("[Combat] %s Counter triggered! PlayerStance=%.1f, EnemyStance=%.1f"),
			*GetOwner()->GetName(), PlayerStance->GetStanceValue(), EnemyStanceValue);
	}
	else
	{
		// 普通弹反成功：玩家架势+15
		PlayerStance->ApplyStanceChange(15.f);

		// 播放普通弹反音效 + 音乐静音（Story-006）
		if (AudioSystem)
		{
			AudioSystem->PlayParrySuccessSound();
			AudioSystem->FadeOutMusic(1.5f);
		}

		UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s Normal parry success. PlayerStance=%.1f"),
			*GetOwner()->GetName(), PlayerStance->GetStanceValue());
	}
}

void UDaMouCombatComponent::TriggerParryFailed()
{
	if (!PlayerStance)
	{
		UE_LOG(LogDaMouCombat, Warning, TEXT("[Combat] %s TriggerParryFailed: PlayerStance is null"), *GetOwner()->GetName());
		return;
	}

	// 弹反失败：玩家架势-20（ADR-0003 §Parry Failed）
	PlayerStance->ApplyStanceChange(-20.f);

	// 播放弹反失败音效（Story-006）
	if (AudioSystem)
	{
		AudioSystem->PlayParryFailedSound();
	}

	UE_LOG(LogDaMouCombat, Verbose, TEXT("[Combat] %s Parry failed. PlayerStance=%.1f"),
		*GetOwner()->GetName(), PlayerStance->GetStanceValue());
}

float UDaMouCombatComponent::GetEnemyStanceValue() const
{
	return EnemyStance ? EnemyStance->GetStanceValue() : 0.f;
}
