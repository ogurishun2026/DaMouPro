// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Audio/DaMouAudioSystemComponent.h"
#include "Foundation/DaMouLog.h"

UDaMouAudioSystemComponent::UDaMouAudioSystemComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDaMouAudioSystemComponent::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogDaMouAudio, Verbose, TEXT("[Audio] %s initialized"), *GetOwner()->GetName());
}

void UDaMouAudioSystemComponent::PlayParrySuccessSound()
{
	LastSoundPlayTime = GetWorld()->GetTimeSeconds();

	// 占位实现：真实音效资产到位后替换为
	// UAudioComponent* AC = UGameplayStatics::SpawnSound2D(this, ParrySuccessSoundCue);
	// AC->FadeIn(0.f, 1.f, 0.f);
	// 当前只记录时间戳供测试验证延迟

	UE_LOG(LogDaMouAudio, Log,
		TEXT("[Audio] %s PlayParrySuccessSound at %.3fs (latency=%.3fms)"),
		*GetOwner()->GetName(), LastSoundPlayTime,
		(GetWorld()->GetTimeSeconds() - LastSoundPlayTime) * 1000.f);
}

void UDaMouAudioSystemComponent::PlayParryCounterSound()
{
	LastSoundPlayTime = GetWorld()->GetTimeSeconds();

	// Counter 专属音效占位
	UE_LOG(LogDaMouAudio, Log,
		TEXT("[Audio] %s PlayParryCounterSound at %.3fs"),
		*GetOwner()->GetName(), LastSoundPlayTime);
}

void UDaMouAudioSystemComponent::PlayParryFailedSound()
{
	LastSoundPlayTime = GetWorld()->GetTimeSeconds();

	// 弹反失败音效占位
	UE_LOG(LogDaMouAudio, Log,
		TEXT("[Audio] %s PlayParryFailedSound at %.3fs"),
		*GetOwner()->GetName(), LastSoundPlayTime);
}

void UDaMouAudioSystemComponent::FadeOutMusic(float DurationSec)
{
	// 占位实现：真实音乐系统到位后替换为
	// USoundMix* SoundMix = ...;
	// UGameplayStatics::SetSoundMixClassOverride(this, MusicSoundClass, FadeAmount, DurationSec);
	UE_LOG(LogDaMouAudio, Log,
		TEXT("[Audio] %s FadeOutMusic (%.1fs)"),
		*GetOwner()->GetName(), DurationSec);
}
