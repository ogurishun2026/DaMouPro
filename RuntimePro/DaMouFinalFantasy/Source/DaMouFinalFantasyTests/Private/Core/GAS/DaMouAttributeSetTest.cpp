// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "Core/GAS/DaMouAttributeSet.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

namespace DaMouAttributeSetTests
{
	struct FGASTestHarness
	{
		UAbilitySystemComponent* ASC = nullptr;
		UDaMouAttributeSet*      Set = nullptr;

		void Setup()
		{
			ASC = NewObject<UAbilitySystemComponent>(GetTransientPackage());
			Set = NewObject<UDaMouAttributeSet>(ASC);
			ASC->AddAttributeSetSubobject<UDaMouAttributeSet>(Set);
		}
	};

	/**
	 * 直接调用 PreAttributeChange 验证 clamp 逻辑。
	 * 不走 ASC.SetNumericAttributeBase()，因为那要求 ASC 已 InitAbilityActorInfo()
	 * 并带真实 OwnerActor —— 在单元测试里搭建那条链不值得。
	 * Clamp 逻辑本身在 PreAttributeChange，直接测它就行。
	 */
	float ClampValue(UDaMouAttributeSet* Set, const FGameplayAttribute& Attr, float InValue)
	{
		float Out = InValue;
		Set->PreAttributeChange(Attr, Out);
		return Out;
	}
}

//-----------------------------------------------------------------------------
// AC-1: 默认值 + 反射查询路径
//   - NewObject 出 AttributeSet：Health=100, MaxHealth=100, AttackPower=10, Defense=0
//   - GetHealthAttribute() 反射查询能拿到 attribute handle
//   - ASC.GetGameplayAttributeValue 通过反射读到 100
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAttributeSetDefaultsTest,
	"DaMou.Combat.GAS.AttributeSet.Defaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAttributeSetDefaultsTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAttributeSetTests;

	FGASTestHarness H;
	H.Setup();
	TestNotNull(TEXT("AttributeSet constructed"), H.Set);
	TestNotNull(TEXT("ASC constructed"), H.ASC);
	if (!H.Set || !H.ASC) { return false; }

	// 默认值（来自 UDaMouAttributeSet::UDaMouAttributeSet 构造）
	TestEqual(TEXT("Default Health=100"),         H.Set->GetHealth(),         100.f);
	TestEqual(TEXT("Default MaxHealth=100"),      H.Set->GetMaxHealth(),      100.f);
	TestEqual(TEXT("Default AttackPower=10"),     H.Set->GetAttackPower(),    10.f);
	TestEqual(TEXT("Default Defense=0"),          H.Set->GetDefense(),        0.f);
	TestEqual(TEXT("Default CritRate=0"),         H.Set->GetCritRate(),       0.f);
	TestEqual(TEXT("Default CritMultiplier=1.5"), H.Set->GetCritMultiplier(), 1.5f);

	// 反射查询路径：ATTRIBUTE_ACCESSORS 生成的 static GetXAttribute()
	FGameplayAttribute HealthAttr = UDaMouAttributeSet::GetHealthAttribute();
	TestTrue(TEXT("GetHealthAttribute returns valid handle"), HealthAttr.IsValid());
	TestEqual(TEXT("Health attribute name"),
		HealthAttr.GetName(), FString(TEXT("Health")));

	FGameplayAttribute DefenseAttr = UDaMouAttributeSet::GetDefenseAttribute();
	TestTrue(TEXT("GetDefenseAttribute returns valid handle"), DefenseAttr.IsValid());

	// 通过 ASC 反射查询 attribute value（这条路径不需要 OwnerActor）
	bool bFound = false;
	const float ValFromASC = H.ASC->GetGameplayAttributeValue(HealthAttr, bFound);
	TestTrue(TEXT("ASC can read Health attribute"), bFound);
	TestEqual(TEXT("ASC reads Health=100"), ValFromASC, 100.f);

	return true;
}

//-----------------------------------------------------------------------------
// AC-2: PreAttributeChange clamp 逻辑
//   直接调 PreAttributeChange 验证 clamp 公式。不依赖 ASC 完整初始化。
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAttributeSetClampTest,
	"DaMou.Combat.GAS.AttributeSet.Clamp",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAttributeSetClampTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAttributeSetTests;

	FGASTestHarness H;
	H.Setup();
	if (!H.Set || !H.ASC) { return false; }

	const FGameplayAttribute HealthAttr         = UDaMouAttributeSet::GetHealthAttribute();
	const FGameplayAttribute MaxHealthAttr      = UDaMouAttributeSet::GetMaxHealthAttribute();
	const FGameplayAttribute AttackPowerAttr    = UDaMouAttributeSet::GetAttackPowerAttribute();
	const FGameplayAttribute DefenseAttr        = UDaMouAttributeSet::GetDefenseAttribute();
	const FGameplayAttribute CritRateAttr       = UDaMouAttributeSet::GetCritRateAttribute();
	const FGameplayAttribute CritMultiplierAttr = UDaMouAttributeSet::GetCritMultiplierAttribute();

	// Health: clamp to [0, MaxHealth]
	TestEqual(TEXT("Health 200 → 100 (clamp to MaxHealth)"),
		ClampValue(H.Set, HealthAttr, 200.f), 100.f);
	TestEqual(TEXT("Health -50 → 0"),
		ClampValue(H.Set, HealthAttr, -50.f), 0.f);
	TestEqual(TEXT("Health 50 → 50 (in range)"),
		ClampValue(H.Set, HealthAttr, 50.f), 50.f);

	// MaxHealth: ≥ 1
	TestEqual(TEXT("MaxHealth 0 → 1"),
		ClampValue(H.Set, MaxHealthAttr, 0.f), 1.f);
	TestEqual(TEXT("MaxHealth -10 → 1"),
		ClampValue(H.Set, MaxHealthAttr, -10.f), 1.f);
	TestEqual(TEXT("MaxHealth 500 → 500"),
		ClampValue(H.Set, MaxHealthAttr, 500.f), 500.f);

	// AttackPower: ≥ 0
	TestEqual(TEXT("AttackPower -1 → 0"),
		ClampValue(H.Set, AttackPowerAttr, -1.f), 0.f);
	TestEqual(TEXT("AttackPower 25 → 25"),
		ClampValue(H.Set, AttackPowerAttr, 25.f), 25.f);

	// Defense: ≥ 0
	TestEqual(TEXT("Defense -100 → 0"),
		ClampValue(H.Set, DefenseAttr, -100.f), 0.f);
	TestEqual(TEXT("Defense 50 → 50"),
		ClampValue(H.Set, DefenseAttr, 50.f), 50.f);

	// CritRate: clamp [0, 1]（ADR-0007 §暴击系统）
	TestEqual(TEXT("CritRate -0.5 → 0"),
		ClampValue(H.Set, CritRateAttr, -0.5f), 0.f);
	TestEqual(TEXT("CritRate 0.3 → 0.3"),
		ClampValue(H.Set, CritRateAttr, 0.3f), 0.3f);
	TestEqual(TEXT("CritRate 1.5 → 1.0"),
		ClampValue(H.Set, CritRateAttr, 1.5f), 1.f);

	// CritMultiplier: clamp [1, 5]
	TestEqual(TEXT("CritMultiplier 0.5 → 1.0"),
		ClampValue(H.Set, CritMultiplierAttr, 0.5f), 1.f);
	TestEqual(TEXT("CritMultiplier 2.5 → 2.5"),
		ClampValue(H.Set, CritMultiplierAttr, 2.5f), 2.5f);
	TestEqual(TEXT("CritMultiplier 10 → 5.0"),
		ClampValue(H.Set, CritMultiplierAttr, 10.f), 5.f);

	return true;
}
