// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"
#include "UObject/Object.h"
#include "DaMouInputIntegrationTest.generated.h"

/** 测试用监听器：记录弹反成功/失败次数 */
UCLASS()
class UDaMouInputIntegrationTestListener : public UObject
{
	GENERATED_BODY()

public:
	int32 SuccessCount = 0;
	int32 FailedCount  = 0;
	int32 ConsecutiveCount = 0;

	UFUNCTION()
	void HandleSuccess()
	{
		++SuccessCount;
	}

	UFUNCTION()
	void HandleFailed()
	{
		++FailedCount;
	}

	UFUNCTION()
	void HandleConsecutiveBumped(int32 NewCount)
	{
		ConsecutiveCount = NewCount;
	}
};
