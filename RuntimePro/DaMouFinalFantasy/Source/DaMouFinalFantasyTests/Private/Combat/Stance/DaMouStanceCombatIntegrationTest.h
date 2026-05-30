// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"
#include "UObject/Object.h"
#include "DaMouStanceCombatIntegrationTest.generated.h"

/** 测试用监听器：记录架势值变化广播 */
UCLASS()
class UDaMouStanceValueChangedListener : public UObject
{
	GENERATED_BODY()

public:
	int32 ValueChangedCount = 0;
	float LastNewValue = 0.f;
	float LastChange = 0.f;

	UFUNCTION()
	void HandleValueChanged(float NewValue, float Change)
	{
		++ValueChangedCount;
		LastNewValue = NewValue;
		LastChange = Change;
	}
};
