// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouDamageCalc.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemComponent.h"

namespace
{
	/**
	 * Capture 集合（ADR-0014 §7）：
	 * - Target.Defense — 不 Snapshot，结算时取目标当前值
	 *
	 * Source.AttackPower 不再 capture：本次伤害值改由 Ability 通过
	 * Spec.SetByCaller(Damage.Base) 注入。
	 */
	struct FDaMouDamageCapture
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(Defense);

		FDaMouDamageCapture()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, Defense, Target, /*bSnapshot=*/false);
		}
	};

	const FDaMouDamageCapture& GetCapture()
	{
		static FDaMouDamageCapture C;
		return C;
	}
}

UDaMouDamageExecution::UDaMouDamageExecution()
{
	const FDaMouDamageCapture& C = GetCapture();
	RelevantAttributesToCapture.Add(C.DefenseDef);
}

void UDaMouDamageExecution::Execute_Implementation(
	const FGameplayEffectCustomExecutionParameters& ExecutionParams,
	FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FDaMouDamageCapture& C = GetCapture();

	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	FAggregatorEvaluateParameters EvalParams;
	EvalParams.SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	EvalParams.TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	float Defense = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.DefenseDef, EvalParams, Defense);

	// SetByCaller(Damage.Base) — 调用方注入本次伤害 base 值。
	// WarnIfNotFound=false：缺失时自行 UE_LOG，避免被 GAS 默认 Warning 污染日志级别。
	const float BaseDamage = Spec.GetSetByCallerMagnitude(
		DaMouCombatTags::Damage_Base,
		/*WarnIfNotFound=*/false,
		/*DefaultIfNotFound=*/0.f);

	if (BaseDamage <= 0.f)
	{
		UE_LOG(LogDaMouDamage, Warning,
			TEXT("DamageExecution: SetByCaller(Damage.Base) missing or non-positive — no damage applied"));
		return;
	}

	FDaMouDamageRequest Request;
	Request.AttackPower = BaseDamage;
	Request.DefenseStat = Defense;
	Request.Type        = EDaMouDamageType::Physical;

	const FDaMouDamageResult Result = DaMouDamageCalc::Calculate(Request);

	UE_LOG(LogDaMouDamage, Verbose,
		TEXT("DamageExecution: Base=%.1f Def=%.1f Mul=%.3f Final=%.1f"),
		BaseDamage, Defense, Result.DefenseMultiplier, Result.FinalDamage);

	if (Result.FinalDamage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UDaMouAttributeSet::GetIncomingDamageAttribute(),
			EGameplayModOp::Additive,
			Result.FinalDamage));
	}
}
