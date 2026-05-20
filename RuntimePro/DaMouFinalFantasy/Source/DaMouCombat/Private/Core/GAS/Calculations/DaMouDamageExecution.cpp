// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Calculations/DaMouDamageExecution.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouDamageCalc.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemComponent.h"

namespace
{
	/**
	 * Capture 集合（ADR-0014 §7）：
	 * - Source.AttackPower（攻击者）— Snapshot 在 Spec 创建时刻取值
	 * - Target.Defense（受击者） — 不 Snapshot，结算时取目标当前值
	 */
	struct FDaMouDamageCapture
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
		DECLARE_ATTRIBUTE_CAPTUREDEF(Defense);

		FDaMouDamageCapture()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, AttackPower, Source, /*bSnapshot=*/true);
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, Defense,     Target, /*bSnapshot=*/false);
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
	RelevantAttributesToCapture.Add(C.AttackPowerDef);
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

	float AttackPower = 0.f;
	float Defense     = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.AttackPowerDef, EvalParams, AttackPower);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.DefenseDef,     EvalParams, Defense);

	FDaMouDamageRequest Request;
	Request.AttackPower = AttackPower;
	Request.DefenseStat = Defense;
	Request.Type = EDaMouDamageType::Physical;

	const FDaMouDamageResult Result = DaMouDamageCalc::Calculate(Request);

	UE_LOG(LogDaMouDamage, Verbose,
		TEXT("DamageExecution: Atk=%.1f Def=%.1f Mul=%.3f Final=%.1f"),
		AttackPower, Defense, Result.DefenseMultiplier, Result.FinalDamage);

	if (Result.FinalDamage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UDaMouAttributeSet::GetIncomingDamageAttribute(),
			EGameplayModOp::Additive,
			Result.FinalDamage));
	}
}
