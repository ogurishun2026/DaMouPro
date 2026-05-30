// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Combat/DaMouCombatComponent.h"
#include "Core/Audio/DaMouAudioSystemComponent.h"
#include "UObject/Object.h"
#include "DaMouAudioIntegrationTest.generated.h"

/** 测试用监听器：记录音效播放次数 */
UCLASS()
class UDaMouAudioIntegrationTestListener : public UObject
{
	GENERATED_BODY()

public:
	int32 ParrySuccessCount = 0;
	int32 ParryCounterCount = 0;
	int32 ParryFailedCount = 0;
	int32 MusicFadeOutCount = 0;
	float LastFadeOutDuration = 0.f;

	UFUNCTION()
	void HandleParrySuccess() { ++ParrySuccessCount; }

	UFUNCTION()
	void HandleParryCounter() { ++ParryCounterCount; }

	UFUNCTION()
	void HandleParryFailed() { ++ParryFailedCount; }
};
