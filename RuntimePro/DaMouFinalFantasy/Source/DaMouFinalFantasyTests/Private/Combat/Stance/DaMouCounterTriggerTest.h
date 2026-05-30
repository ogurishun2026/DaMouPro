// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "UObject/Object.h"
#include "DaMouCounterTriggerTest.generated.h"

/** 测试用监听器：记录 Counter 触发次数 */
UCLASS()
class UDaMouCounterTriggerTestListener : public UObject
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
