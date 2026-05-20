// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "DaMouDamageExecution.generated.h"

/**
 * 伤害 GE Execution（ADR-0014 §7 协作 boundary）。
 *
 * 角色：把 GAS 的 Source/Target Attribute capture 与 Foundation 层纯函数
 * DaMouDamageCalc 桥接起来。
 *
 *   Source.AttackPower + Target.Defense
 *     → DaMouDamageCalc::Calculate(Request)
 *     → AddOutputModifier(IncomingDamage, Additive, Result.FinalDamage)
 *     → AttributeSet::PostGameplayEffectExecute 把 IncomingDamage 转成 Health 扣减
 *
 * 不在本类中：暴击 / 弹反 / 元素抗性等 — 留待后续 story 在 Calculate 流程中扩展。
 */
UCLASS()
class DAMOUCOMBAT_API UDaMouDamageExecution : public UGameplayEffectExecutionCalculation
{
	GENERATED_BODY()

public:
	UDaMouDamageExecution();

	virtual void Execute_Implementation(
		const FGameplayEffectCustomExecutionParameters& ExecutionParams,
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
};
