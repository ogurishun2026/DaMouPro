// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Foundation/DaMouDamageCalc.h"

namespace DaMouDamageCalc
{
	// 减免上限：multiplier 最小 0.1（即最多减免 90%）。ADR-0007 §Decision。
	static constexpr float MinDefenseMultiplier = 0.1f;
	static constexpr float DefenseCurveK = 100.f;

	// 暴击 clamp 范围。ADR-0007 §暴击系统：CritRate ∈ [0,1]，CritMultiplier ∈ [1,5]。
	static constexpr float MaxCritRate = 1.f;
	static constexpr float MinCritMultiplier = 1.f;
	static constexpr float MaxCritMultiplier = 5.f;

	// 弹反 clamp 范围。ADR-0007 §弹反伤害：ParryMultiplier 个体 ≤ 8，
	// 与 CombinedMultiplierCap 同值是约定（弹反单独触发也不应破上限）。
	static constexpr float MinParryMultiplier = 1.f;
	static constexpr float MaxParryMultiplier = CombinedMultiplierCap;

	float CalculateDefenseMultiplier(float DefenseStat)
	{
		const float SafeDefense = FMath::Max(0.f, DefenseStat);
		const float Multiplier = 1.f - SafeDefense / (SafeDefense + DefenseCurveK);
		return FMath::Max(MinDefenseMultiplier, Multiplier);
	}

	float CalculateBaseDamage(float AttackPower, float DefenseStat)
	{
		const float SafeAttack = FMath::Max(0.f, AttackPower);
		return SafeAttack * CalculateDefenseMultiplier(DefenseStat);
	}

	float DefaultRand()
	{
		return FMath::FRand();
	}

	FCritResult CalculateWithCrit(
		float BaseDamage,
		float CritRate,
		float CritMultiplier,
		const FRandStream& Rand)
	{
		FCritResult R;

		const float SafeRate = FMath::Clamp(CritRate, 0.f, MaxCritRate);
		const float SafeMul  = FMath::Clamp(CritMultiplier, MinCritMultiplier, MaxCritMultiplier);

		const float Roll = Rand ? Rand() : DefaultRand();
		R.bIsCritical = Roll < SafeRate;
		R.AppliedMultiplier = R.bIsCritical ? SafeMul : 1.f;
		R.FinalDamage = FMath::Max(0.f, BaseDamage) * R.AppliedMultiplier;
		return R;
	}

	float CalculateCombinedMultiplier(
		bool  bIsCritical,
		float CritMultiplier,
		bool  bIsParry,
		float ParryMultiplier)
	{
		const float CritFactor  = bIsCritical
			? FMath::Clamp(CritMultiplier,  MinCritMultiplier,  MaxCritMultiplier)
			: 1.f;
		const float ParryFactor = bIsParry
			? FMath::Clamp(ParryMultiplier, MinParryMultiplier, MaxParryMultiplier)
			: 1.f;
		return FMath::Min(CritFactor * ParryFactor, CombinedMultiplierCap);
	}

	FDaMouDamageResult Calculate(const FDaMouDamageRequest& Request, const FRandStream& Rand)
	{
		FDaMouDamageResult R;
		R.DefenseMultiplier = CalculateDefenseMultiplier(Request.DefenseStat);
		R.BaseDamage        = FMath::Max(0.f, Request.AttackPower) * R.DefenseMultiplier;
		R.Type              = Request.Type;

		// 暴击 RNG roll —— 决定 bIsCritical
		const FCritResult Crit = CalculateWithCrit(
			R.BaseDamage, Request.CritRate, Request.CritMultiplier, Rand);
		R.bIsCritical = Crit.bIsCritical;
		R.bIsParry    = Request.bIsParry;

		// Combined multiplier（cap 8.0）：暴击 + 弹反叠加
		const float Combined = CalculateCombinedMultiplier(
			R.bIsCritical, Request.CritMultiplier,
			R.bIsParry,    Request.ParryMultiplier);
		R.FinalDamage = R.BaseDamage * Combined;
		return R;
	}
}
