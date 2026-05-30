// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "Core/GAS/Abilities/DaMouAbility_Parry.h"
#include "AbilityParryTest.generated.h"

class UGameplayEffect;

/**
 * 测试-only Parry Ability：基类 Abstract，需具体派生才能 GiveAbility。
 * 同时 hardcode CounterDamageEffectClass，避免 CDO setter 时序坑（见
 * UDaMouTestAttackAbility 同方案）。
 */
UCLASS()
class UDaMouTestParryAbility : public UDaMouAbility_Parry
{
	GENERATED_BODY()

public:
	UDaMouTestParryAbility();

	void SetCounterBaseDamageForTest(float V) { CounterBaseDamage = V; }
	void SetParryMultiplierForTest(float V)   { ParryMultiplier = V; }
	void SetRequireParryWindowForTest(bool b) { bRequireParryWindow = b; }
	void SetParrySuccessMontageForTest(class UAnimMontage* M) { ParrySuccessMontage = M; }
};

/**
 * 测试-only GE：DurationPolicy=Instant + DaMouDamageExecution。
 * 与 UDaMouTestDamageGE / UDaMouAbilityAttackTestGE 同源；这里独立一个
 * 让测试文件自包含。
 */
UCLASS()
class UDaMouAbilityParryTestGE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDaMouAbilityParryTestGE();
};
