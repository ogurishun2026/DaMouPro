// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "UObject/Object.h"
#include "DamageEventTest.generated.h"

/**
 * 测试-only GE：DurationPolicy=Instant + DaMouDamageExecution。
 * 与 AbilityParryTestGE / AbilityAttackTestGE 同源，独立一个让此文件自包含。
 */
UCLASS()
class UDaMouDamageEventTestGE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDaMouDamageEventTestGE();
};

/**
 * 测试-only listener：DynamicMulticastDelegate 要求 UObject 接收。
 */
UCLASS()
class UDaMouDamageEventListener : public UObject
{
	GENERATED_BODY()

public:
	int32 DamageCount = 0;
	int32 DiedCount   = 0;
	float LastAmount  = 0.f;
	TWeakObjectPtr<AActor> LastInstigator;

	UFUNCTION() void HandleDamage(float Amount, AActor* Instigator)
	{
		++DamageCount;
		LastAmount = Amount;
		LastInstigator = Instigator;
	}

	UFUNCTION() void HandleDied()
	{
		++DiedCount;
	}
};
