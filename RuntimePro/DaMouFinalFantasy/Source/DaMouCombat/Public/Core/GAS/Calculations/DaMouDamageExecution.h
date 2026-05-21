// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "DaMouDamageExecution.generated.h"

/**
 * 伤害 GE Execution（ADR-0014 §7 协作 boundary）。
 *
 * 角色：把 GAS 的 Spec SetByCaller + Target Defense capture 与 Foundation 层
 * 纯函数 DaMouDamageCalc 桥接起来。
 *
 *   Spec.SetByCaller(Damage.Base) [BaseDamage]  +  Target.Defense [capture]
 *     → DaMouDamageCalc::Calculate(Request)
 *     → AddOutputModifier(IncomingDamage, Additive, Result.FinalDamage)
 *     → AttributeSet::PostGameplayEffectExecute 把 IncomingDamage 转成 Health 扣减
 *
 * SetByCaller 路径（ADR-0014 §Open Items 选项落地）：调用方（UDaMouAbility_Attack
 * 或外部 ApplyDamage 入口）通过 AssignTagSetByCallerMagnitude(Damage.Base, Amount)
 * 注入本次伤害值，DamageExecution 不再 capture Source.AttackPower。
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
