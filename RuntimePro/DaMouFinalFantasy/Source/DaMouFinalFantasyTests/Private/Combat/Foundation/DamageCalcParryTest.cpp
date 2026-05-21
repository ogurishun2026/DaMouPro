// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Foundation/DaMouDamageCalc.h"

// damage-calc-003 弹反伤害纯函数测试。ADR-0007 §弹反伤害 + §Combined Multiplier：
//   ParryFactor = bIsParry ? clamp(ParryMul, 1, 8) : 1.0
//   CombinedMul = min(CritFactor × ParryFactor, 8.0)
//   FinalDamage = BaseDamage × CombinedMul

namespace
{
	static constexpr float Tolerance = 0.001f;

	// 永不暴击（Roll=0.999 ≥ 任何 Rate < 1）
	auto NeverCrit = []() -> float { return 0.999f; };
	// 必暴击（Roll=0.0 < 任何 Rate > 0）
	auto AlwaysCrit = []() -> float { return 0.f; };
}

//-----------------------------------------------------------------------------
// AC-1: bIsParry=false → ParryMultiplier 不生效
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageParryDisabledTest,
	"DaMou.Combat.Damage.Parry.Disabled",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageParryDisabledTest::RunTest(const FString& Parameters)
{
	const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
		/*bCrit=*/false, /*CritMul=*/3.f,
		/*bParry=*/false, /*ParryMul=*/2.5f);
	TestEqual(TEXT("AC-1 bIsParry=false → 1.0"), Mul, 1.f, Tolerance);

	// struct 路径：Crit RNG 不触发 + bIsParry=false → Final = BaseDamage
	FDaMouDamageRequest Req;
	Req.AttackPower = 100.f;
	Req.DefenseStat = 0.f;
	Req.bIsParry    = false;
	Req.ParryMultiplier = 2.5f;
	const FDaMouDamageResult R = DaMouDamageCalc::Calculate(Req, NeverCrit);
	TestFalse(TEXT("AC-1 bIsParry=false R.bIsParry=false"), R.bIsParry);
	TestEqual(TEXT("AC-1 Final = BaseDamage = 100"), R.FinalDamage, 100.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: bIsParry=true 单独触发 → Final = Base × 2.5（默认 ParryMul）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageParrySoloTest,
	"DaMou.Combat.Damage.Parry.Solo",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageParrySoloTest::RunTest(const FString& Parameters)
{
	const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
		false, 3.f, true, 2.5f);
	TestEqual(TEXT("AC-2 弹反单独 = 2.5"), Mul, 2.5f, Tolerance);

	FDaMouDamageRequest Req;
	Req.AttackPower = 100.f;
	Req.bIsParry    = true;
	Req.ParryMultiplier = 2.5f;
	const FDaMouDamageResult R = DaMouDamageCalc::Calculate(Req, NeverCrit);
	TestTrue(TEXT("AC-2 R.bIsParry=true"), R.bIsParry);
	TestEqual(TEXT("AC-2 Final = 100 × 2.5 = 250"), R.FinalDamage, 250.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 暴击 + 弹反同时 → Combined cap 8.0
//   CritMul=3, ParryMul=2.5 → 7.5 < 8.0 → 取 7.5
//   CritMul=5, ParryMul=2.5 → 12.5 → cap 8.0
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageParryCombinedCapTest,
	"DaMou.Combat.Damage.Parry.CombinedCap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageParryCombinedCapTest::RunTest(const FString& Parameters)
{
	// 未触上限
	{
		const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
			true, 3.f, true, 2.5f);
		TestEqual(TEXT("AC-3 暴击3 × 弹反2.5 = 7.5"), Mul, 7.5f, Tolerance);
	}

	// 触上限：暴击5 × 弹反2.5 = 12.5 → cap 8.0
	{
		const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
			true, 5.f, true, 2.5f);
		TestEqual(TEXT("AC-3 cap 8.0"), Mul, 8.f, Tolerance);
	}

	// struct 路径：必暴击 + 弹反 + Mul=5 → cap 8.0
	{
		FDaMouDamageRequest Req;
		Req.AttackPower = 100.f;
		Req.CritRate = 1.f;
		Req.CritMultiplier = 5.f;
		Req.bIsParry = true;
		Req.ParryMultiplier = 2.5f;
		const FDaMouDamageResult R = DaMouDamageCalc::Calculate(Req, AlwaysCrit);
		TestTrue(TEXT("AC-3 R.bIsCritical=true"), R.bIsCritical);
		TestTrue(TEXT("AC-3 R.bIsParry=true"), R.bIsParry);
		TestEqual(TEXT("AC-3 Final = 100 × 8.0 cap = 800"), R.FinalDamage, 800.f, Tolerance);
	}
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: ParryMultiplier clamp [1, 8]
//   ParryMul=0.5 → clamp 1.0（弹反但不放大）
//   ParryMul=99 → clamp 8.0（个体上限 = Combined Cap）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageParryMulClampTest,
	"DaMou.Combat.Damage.Parry.MulClamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageParryMulClampTest::RunTest(const FString& Parameters)
{
	// ParryMul=0.5 → 1.0
	{
		const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
			false, 1.f, true, 0.5f);
		TestEqual(TEXT("AC-4 ParryMul=0.5 clamp 1.0"), Mul, 1.f, Tolerance);
	}

	// ParryMul=99 单独 → cap 8.0
	{
		const float Mul = DaMouDamageCalc::CalculateCombinedMultiplier(
			false, 1.f, true, 99.f);
		TestEqual(TEXT("AC-4 ParryMul=99 clamp 8.0"), Mul, 8.f, Tolerance);
	}

	// 防御衰减下：Def=100 (Mul=0.5)，Atk=200 → BaseDamage=100，弹反 2.5x → 250
	{
		FDaMouDamageRequest Req;
		Req.AttackPower = 200.f;
		Req.DefenseStat = 100.f;
		Req.bIsParry = true;
		Req.ParryMultiplier = 2.5f;
		const FDaMouDamageResult R = DaMouDamageCalc::Calculate(Req, NeverCrit);
		TestEqual(TEXT("AC-4 BaseDamage 防御后 = 100"), R.BaseDamage, 100.f, Tolerance);
		TestEqual(TEXT("AC-4 Final = 100 × 2.5 = 250"), R.FinalDamage, 250.f, Tolerance);
	}
	return true;
}
