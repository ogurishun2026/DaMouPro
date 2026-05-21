// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Foundation/DaMouDamageCalc.h"

// damage-calc-002 暴击纯函数测试。ADR-0007 §暴击系统：
//   bIsCrit = Rand() < clamp(CritRate, 0, 1)
//   Multiplier = bIsCrit ? clamp(CritMultiplier, 1, 5) : 1.0
//   FinalDamage = BaseDamage × Multiplier
//
// 通过 FRandStream lambda 注入确定性 RNG，避免依赖 FMath::FRand 真随机。

namespace
{
	static constexpr float Tolerance = 0.001f;

	// 永远返回 0.0 → 必然小于任何 CritRate > 0 → 必暴击
	auto AlwaysCrit = []() -> float { return 0.f; };

	// 永远返回 0.999 → 永远 ≥ 任何 CritRate < 1 → 不暴击
	auto NeverCrit = []() -> float { return 0.999f; };
}

//-----------------------------------------------------------------------------
// AC-1: CritRate=0 → 必不暴击；FinalDamage == BaseDamage
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageCritRateZeroTest,
	"DaMou.Combat.Damage.Crit.RateZero",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageCritRateZeroTest::RunTest(const FString& Parameters)
{
	// AlwaysCrit RNG 也救不了 CritRate=0：Roll=0 < 0 == false
	const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
		/*BaseDamage=*/50.f, /*CritRate=*/0.f, /*CritMultiplier=*/2.f, AlwaysCrit);

	TestFalse(TEXT("AC-1 CritRate=0 不暴击"), R.bIsCritical);
	TestEqual(TEXT("AC-1 FinalDamage == BaseDamage"), R.FinalDamage, 50.f, Tolerance);
	TestEqual(TEXT("AC-1 AppliedMultiplier == 1.0"), R.AppliedMultiplier, 1.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: CritRate=1 + CritMultiplier=2 → 必暴击；FinalDamage = Base × 2
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageCritRateOneTest,
	"DaMou.Combat.Damage.Crit.RateOne",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageCritRateOneTest::RunTest(const FString& Parameters)
{
	// NeverCrit RNG (0.999) 仍 < CritRate=1.0 → 必暴击
	const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
		/*BaseDamage=*/50.f, /*CritRate=*/1.f, /*CritMultiplier=*/2.f, NeverCrit);

	TestTrue(TEXT("AC-2 CritRate=1 必暴击"), R.bIsCritical);
	TestEqual(TEXT("AC-2 FinalDamage = 50 × 2 = 100"), R.FinalDamage, 100.f, Tolerance);
	TestEqual(TEXT("AC-2 AppliedMultiplier == 2.0"), R.AppliedMultiplier, 2.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: CritRate/Multiplier clamp 边界
//   - CritRate > 1 → 视为 1
//   - CritRate < 0 → 视为 0
//   - CritMultiplier > 5 → 视为 5
//   - CritMultiplier < 1 → 视为 1（即不放大）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageCritClampTest,
	"DaMou.Combat.Damage.Crit.Clamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageCritClampTest::RunTest(const FString& Parameters)
{
	// CritRate=2.0 应 clamp 到 1.0；用 NeverCrit RNG (0.999) 仍触发
	{
		const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
			50.f, /*CritRate=*/2.f, /*CritMultiplier=*/3.f, NeverCrit);
		TestTrue(TEXT("AC-3 CritRate=2 clamp 后仍暴击"), R.bIsCritical);
	}

	// CritRate=-0.5 应 clamp 到 0；用 AlwaysCrit RNG (0.0) 仍不暴击
	{
		const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
			50.f, /*CritRate=*/-0.5f, /*CritMultiplier=*/3.f, AlwaysCrit);
		TestFalse(TEXT("AC-3 CritRate=-0.5 clamp 0 → 不暴击"), R.bIsCritical);
		TestEqual(TEXT("AC-3 FinalDamage 维持 BaseDamage"), R.FinalDamage, 50.f, Tolerance);
	}

	// CritMultiplier=10 应 clamp 到 5
	{
		const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
			50.f, 1.f, /*CritMultiplier=*/10.f, AlwaysCrit);
		TestTrue(TEXT("AC-3 必暴击"), R.bIsCritical);
		TestEqual(TEXT("AC-3 CritMultiplier=10 clamp 5 → FinalDamage = 250"),
			R.FinalDamage, 250.f, Tolerance);
		TestEqual(TEXT("AC-3 AppliedMultiplier == 5.0"), R.AppliedMultiplier, 5.f, Tolerance);
	}

	// CritMultiplier=0.5 应 clamp 到 1（暴击但伤害不放大）
	{
		const DaMouDamageCalc::FCritResult R = DaMouDamageCalc::CalculateWithCrit(
			50.f, 1.f, /*CritMultiplier=*/0.5f, AlwaysCrit);
		TestTrue(TEXT("AC-3 必暴击"), R.bIsCritical);
		TestEqual(TEXT("AC-3 CritMultiplier=0.5 clamp 1 → FinalDamage = 50"),
			R.FinalDamage, 50.f, Tolerance);
	}
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Calculate() struct 形式 — 防御衰减 + 暴击叠加
//   Def=100 (Mul=0.5) + Atk=100 → BaseDamage=50
//   CritRate=1 CritMul=2 → FinalDamage = 50 × 2 = 100
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageCritStructIntegrationTest,
	"DaMou.Combat.Damage.Crit.StructIntegration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageCritStructIntegrationTest::RunTest(const FString& Parameters)
{
	FDaMouDamageRequest Req;
	Req.AttackPower    = 100.f;
	Req.DefenseStat    = 100.f;   // → DefMul=0.5 → BaseDamage=50
	Req.CritRate       = 1.f;
	Req.CritMultiplier = 2.f;

	const FDaMouDamageResult R = DaMouDamageCalc::Calculate(Req, AlwaysCrit);

	TestEqual(TEXT("AC-4 DefenseMultiplier 0.5"), R.DefenseMultiplier, 0.5f, Tolerance);
	TestEqual(TEXT("AC-4 BaseDamage (防御衰减后) = 50"), R.BaseDamage, 50.f, Tolerance);
	TestTrue(TEXT("AC-4 bIsCritical true"), R.bIsCritical);
	TestEqual(TEXT("AC-4 FinalDamage = 50 × 2 = 100"), R.FinalDamage, 100.f, Tolerance);

	// 同样参数 + NeverCrit RNG → 不暴击，FinalDamage = BaseDamage
	const FDaMouDamageResult RNo = DaMouDamageCalc::Calculate(Req, [](){ return 1.0f; });
	TestFalse(TEXT("AC-4 RNG=1.0 不触发暴击"), RNo.bIsCritical);
	TestEqual(TEXT("AC-4 不暴击 FinalDamage = BaseDamage = 50"),
		RNo.FinalDamage, 50.f, Tolerance);
	return true;
}
