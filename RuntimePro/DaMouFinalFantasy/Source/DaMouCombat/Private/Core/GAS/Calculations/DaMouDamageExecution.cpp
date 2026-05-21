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
	 * - Target.Defense        — 不 Snapshot，结算时取目标当前值
	 * - Source.CritRate       — Snapshot，攻击时刻冻结（避免 buff 在动画中过期影响判定）
	 * - Source.CritMultiplier — Snapshot 同上
	 *
	 * Source.AttackPower 不 capture：本次伤害值由 Ability 通过
	 * Spec.SetByCaller(Damage.Base) 注入。
	 */
	struct FDaMouDamageCapture
	{
		DECLARE_ATTRIBUTE_CAPTUREDEF(Defense);
		DECLARE_ATTRIBUTE_CAPTUREDEF(CritRate);
		DECLARE_ATTRIBUTE_CAPTUREDEF(CritMultiplier);

		FDaMouDamageCapture()
		{
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, Defense,        Target, /*bSnapshot=*/false);
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, CritRate,       Source, /*bSnapshot=*/true);
			DEFINE_ATTRIBUTE_CAPTUREDEF(UDaMouAttributeSet, CritMultiplier, Source, /*bSnapshot=*/true);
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
	RelevantAttributesToCapture.Add(C.CritRateDef);
	RelevantAttributesToCapture.Add(C.CritMultiplierDef);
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

	float Defense        = 0.f;
	float CritRate       = 0.f;
	float CritMultiplier = 1.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.DefenseDef,        EvalParams, Defense);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.CritRateDef,       EvalParams, CritRate);
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(C.CritMultiplierDef, EvalParams, CritMultiplier);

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

	// SetByCaller(Damage.ParryMultiplier) — UDaMouAbility_Parry 反击路径注入；
	// 普通攻击不传，GetSetByCallerMagnitude 找不到时返回 -1（哨兵）。
	// audit M-1：原判定 > 1.0 让蓝图配 1.0 时静默退化为普通伤害；改为
	// "tag 存在即视为弹反"（用 -1 哨兵区分"未注入"vs"注入了 1.0"）。
	const float ParryMul = Spec.GetSetByCallerMagnitude(
		DaMouCombatTags::Damage_ParryMultiplier,
		/*WarnIfNotFound=*/false,
		/*DefaultIfNotFound=*/-1.f);
	const bool  bIsParry = ParryMul > 0.f;  // -1 哨兵 → false；任何 >= 0 的注入值都视为弹反

	FDaMouDamageRequest Request;
	Request.AttackPower    = BaseDamage;
	Request.DefenseStat    = Defense;
	Request.CritRate       = CritRate;
	Request.CritMultiplier = CritMultiplier;
	Request.bIsParry       = bIsParry;
	Request.ParryMultiplier = bIsParry ? ParryMul : 1.f;
	Request.Type           = bIsParry ? EDaMouDamageType::Parry : EDaMouDamageType::Physical;

	// 暴击 RNG 走默认 FMath::FRand（运行时不确定，单测走 Foundation 层直接注入 lambda）
	const FDaMouDamageResult Result = DaMouDamageCalc::Calculate(Request);

	UE_LOG(LogDaMouDamage, Verbose,
		TEXT("DamageExecution: Base=%.1f Def=%.1f Mul=%.3f Crit=%s Parry=%s Final=%.1f"),
		BaseDamage, Defense, Result.DefenseMultiplier,
		Result.bIsCritical ? TEXT("yes") : TEXT("no"),
		Result.bIsParry    ? TEXT("yes") : TEXT("no"),
		Result.FinalDamage);

	if (Result.FinalDamage > 0.f)
	{
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(
			UDaMouAttributeSet::GetIncomingDamageAttribute(),
			EGameplayModOp::Additive,
			Result.FinalDamage));
	}
}
