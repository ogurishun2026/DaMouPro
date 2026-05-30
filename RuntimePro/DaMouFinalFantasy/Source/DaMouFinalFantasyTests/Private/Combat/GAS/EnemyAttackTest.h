// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/GAS/Abilities/DaMouAbility_EnemyAttack.h"
#include "GameplayEffect.h"
#include "EnemyAttackTest.generated.h"

/**
 * 测试-only EnemyAttack：基类 Abstract，需具体派生才能 GiveAbility。
 * 同时 hardcode DamageEffectClass，避免 CDO setter 时序坑（与 AbilityAttackTest 同方案）。
 */
UCLASS()
class UDaMouTestEnemyAttackAbility : public UDaMouAbility_EnemyAttack
{
	GENERATED_BODY()

public:
	UDaMouTestEnemyAttackAbility();
};

/**
 * 测试-only GE：DurationPolicy=Instant + DaMouDamageExecution。
 */
UCLASS()
class UDaMouEnemyAttackTestGE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDaMouEnemyAttackTestGE();
};
