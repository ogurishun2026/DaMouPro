// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "UObject/Object.h"
#include "DaMouStanceSystemTest.generated.h"

/** 测试用监听器：记录状态变化次数 */
UCLASS()
class UDaMouStanceSystemTestListener : public UObject
{
	GENERATED_BODY()

public:
	int32 StateChangedCount = 0;
	EDaMouStanceState LastNewState = EDaMouStanceState::Mid;

	UFUNCTION()
	void HandleStateChanged(EDaMouStanceState NewState)
	{
		++StateChangedCount;
		LastNewState = NewState;
	}
};
