// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "ParryComponentTest.generated.h"

/** 测试-only listener：DynamicMulticastDelegate 要求 UObject 接收，
 *  testing namespace 内的裸 struct FHarness 不能直连。 */
UCLASS()
class UDaMouParryTestListener : public UObject
{
	GENERATED_BODY()
public:
	int32 SuccessCount = 0;
	int32 FailedCount  = 0;

	UFUNCTION() void HandleSuccess() { ++SuccessCount; }
	UFUNCTION() void HandleFailed()  { ++FailedCount; }
};
