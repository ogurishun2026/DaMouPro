// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "AbilityAttackTest.generated.h"

/**
 * 测试-only Ability：UDaMouAbility_Attack 是 Abstract，不能直接 GiveAbility。
 * 这里出一个最小可实例化派生 + 暴露 test-only setter（基类字段是 protected，
 * 通过派生类的 public 方法转发给 harness）。
 *
 * 同时重写 GetAttackTargetASC：测试不走 GameplayEvent 路径（Ability 无 trigger
 * tag 配置时 EventData 路径不稳），改由 harness 通过 SetTestTargetASC 直接
 * 注入目标 ASC。
 *
 * 不放进 DaMouCombat：测试 fixture 不应进 runtime 模块。
 */
UCLASS()
class UDaMouTestAttackAbility : public UDaMouAbility_Attack
{
	GENERATED_BODY()

public:
	UDaMouTestAttackAbility();

	void SetBaseDamageForTest(float V) { BaseDamage = V; }
	void SetTestTargetASC(UAbilitySystemComponent* InASC) { TestTargetASC = InASC; }

protected:
	virtual UAbilitySystemComponent* GetAttackTargetASC(const FGameplayEventData* TriggerEventData) const override
	{
		// 优先用测试注入；fallback 走基类 EventData 路径
		if (TestTargetASC.IsValid()) { return TestTargetASC.Get(); }
		return Super::GetAttackTargetASC(TriggerEventData);
	}

	TWeakObjectPtr<UAbilitySystemComponent> TestTargetASC;
};

/**
 * 测试-only GE：基类 GE Damage Spec，CDO 挂 UDaMouDamageExecution。
 * 与 DamageExecutionTest.h 中的 UDaMouTestDamageGE 同源同义；这里再起一个
 * 独立类是为了让 AbilityAttackTest 自包含、可单独读懂，不依赖另一个测试文件。
 */
UCLASS()
class UDaMouAbilityAttackTestGE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDaMouAbilityAttackTestGE();
};
