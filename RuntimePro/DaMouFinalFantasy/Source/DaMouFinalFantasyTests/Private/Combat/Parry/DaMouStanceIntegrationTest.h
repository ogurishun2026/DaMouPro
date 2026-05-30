// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Combat/DaMouCombatComponent.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "UObject/Object.h"
#include "DaMouStanceIntegrationTest.generated.h"

/** 测试用监听器：记录 Counter 广播次数 */
UCLASS()
class UDaMouStanceIntegrationTestListener : public UObject
{
	GENERATED_BODY()

public:
	int32 CounterTriggeredCount = 0;

	UFUNCTION()
	void HandleCounterTriggered()
	{
		++CounterTriggeredCount;
	}
};
