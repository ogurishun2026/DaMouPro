// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Foundation/DaMouDamageCalc.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

// ADR-0007 防御衰减公式：multiplier = 1 - D/(D+100), clamp ≥ 0.1
// damage = AttackPower * multiplier

namespace
{
	// 浮点 tolerance：单次乘法 + 除法精度，0.001 足够
	static constexpr float Tolerance = 0.001f;
}

//-----------------------------------------------------------------------------
// AC-1: Defense = 0 → 无减免
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageDefenseZeroTest,
	"DaMou.Combat.Damage.DefenseFormula.Zero",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageDefenseZeroTest::RunTest(const FString& Parameters)
{
	const float D = DaMouDamageCalc::CalculateBaseDamage(50.f, 0.f);
	TestEqual(TEXT("AttackPower=50, Defense=0 → 50.0"), D, 50.f, Tolerance);

	// 防御乘数也直接验证
	const float M = DaMouDamageCalc::CalculateDefenseMultiplier(0.f);
	TestEqual(TEXT("DefenseMultiplier(0) == 1.0"), M, 1.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Defense = 100 → 约 50% 减免（multiplier = 0.5）
//
// Note: GDD/Story 写 "≈17" 是用 attack=50 算的另一种公式；ADR-0007 公式
// 在 Def=100 时 multiplier=0.5，所以 attack=50 → damage=25。
// 这里以 ADR-0007 为准（control-manifest 引用的是 ADR-0007 公式）。
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageDefenseHundredTest,
	"DaMou.Combat.Damage.DefenseFormula.Hundred",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageDefenseHundredTest::RunTest(const FString& Parameters)
{
	const float M = DaMouDamageCalc::CalculateDefenseMultiplier(100.f);
	TestEqual(TEXT("DefenseMultiplier(100) == 0.5"), M, 0.5f, Tolerance);

	const float D = DaMouDamageCalc::CalculateBaseDamage(50.f, 100.f);
	TestEqual(TEXT("AttackPower=50, Defense=100 → 25.0"), D, 25.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: Defense = 1000 → 90% 减免上限（multiplier clamp 到 0.1）
//
// Raw multiplier = 1 - 1000/1100 ≈ 0.0909 → clamp 0.1
// damage = 50 * 0.1 = 5.0
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageDefenseCapTest,
	"DaMou.Combat.Damage.DefenseFormula.Cap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageDefenseCapTest::RunTest(const FString& Parameters)
{
	const float M = DaMouDamageCalc::CalculateDefenseMultiplier(1000.f);
	TestEqual(TEXT("DefenseMultiplier(1000) clamped to 0.1"), M, 0.1f, Tolerance);

	const float D = DaMouDamageCalc::CalculateBaseDamage(50.f, 1000.f);
	TestEqual(TEXT("AttackPower=50, Defense=1000 → 5.0 (90% cap)"), D, 5.f, Tolerance);

	// 极端值也应保持 clamp
	const float MExtreme = DaMouDamageCalc::CalculateDefenseMultiplier(999999.f);
	TestEqual(TEXT("DefenseMultiplier(999999) still clamped to 0.1"),
		MExtreme, 0.1f, Tolerance);

	const float DExtreme = DaMouDamageCalc::CalculateBaseDamage(50.f, 999999.f);
	TestEqual(TEXT("AttackPower=50, Defense=999999 → 5.0 (cap holds)"),
		DExtreme, 5.f, Tolerance);
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 负防御视为 0；负攻击视为 0
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouDamageNegativeInputTest,
	"DaMou.Combat.Damage.DefenseFormula.NegativeInput",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouDamageNegativeInputTest::RunTest(const FString& Parameters)
{
	// 负防御 → 视为 0 → 无减免
	const float D1 = DaMouDamageCalc::CalculateBaseDamage(50.f, -50.f);
	TestEqual(TEXT("Negative defense treated as 0 → 50.0"), D1, 50.f, Tolerance);

	const float D2 = DaMouDamageCalc::CalculateBaseDamage(50.f, -9999.f);
	TestEqual(TEXT("Very negative defense → 50.0"), D2, 50.f, Tolerance);

	// 负攻击 → 视为 0
	const float D3 = DaMouDamageCalc::CalculateBaseDamage(-50.f, 0.f);
	TestEqual(TEXT("Negative attack → 0.0"), D3, 0.f, Tolerance);

	// 0 攻击
	const float D4 = DaMouDamageCalc::CalculateBaseDamage(0.f, 100.f);
	TestEqual(TEXT("Zero attack → 0.0"), D4, 0.f, Tolerance);

	// struct 形式同样适用
	FDaMouDamageRequest Req{50.f, 100.f, EDaMouDamageType::Physical};
	FDaMouDamageResult Res = DaMouDamageCalc::Calculate(Req);
	TestEqual(TEXT("struct: BaseDamage = 25"),        Res.BaseDamage,        25.f, Tolerance);
	TestEqual(TEXT("struct: FinalDamage = 25"),       Res.FinalDamage,       25.f, Tolerance);
	TestEqual(TEXT("struct: DefenseMultiplier = 0.5"), Res.DefenseMultiplier, 0.5f, Tolerance);
	TestFalse(TEXT("struct: bIsCritical=false"), Res.bIsCritical);
	TestFalse(TEXT("struct: bIsParry=false"),    Res.bIsParry);
	return true;
}
