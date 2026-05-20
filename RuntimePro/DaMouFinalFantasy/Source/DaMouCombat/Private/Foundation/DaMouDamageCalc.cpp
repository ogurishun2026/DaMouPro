// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Foundation/DaMouDamageCalc.h"

namespace DaMouDamageCalc
{
	// 减免上限：multiplier 最小 0.1（即最多减免 90%）。ADR-0007 §Decision。
	static constexpr float MinDefenseMultiplier = 0.1f;
	static constexpr float DefenseCurveK = 100.f;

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

	FDaMouDamageResult Calculate(const FDaMouDamageRequest& Request)
	{
		FDaMouDamageResult R;
		R.DefenseMultiplier = CalculateDefenseMultiplier(Request.DefenseStat);
		R.BaseDamage        = FMath::Max(0.f, Request.AttackPower) * R.DefenseMultiplier;
		R.FinalDamage       = R.BaseDamage;
		R.Type              = Request.Type;
		// 暴击/弹反 由 Story-002/003 在此基础上扩展
		return R;
	}
}
