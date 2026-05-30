// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/Stance/DaMouStanceCombatIntegrationTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"

// Story-004 Stance Integration 集成测试：架势伤害修正 + UI 广播。

namespace DaMouStanceCombatIntegrationTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouStanceSystemComponent* Comp = nullptr;
		UDaMouStanceValueChangedListener* ValueListener = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Comp = NewObject<UDaMouStanceSystemComponent>(Owner);
			Comp->RegisterComponent();

			ValueListener = NewObject<UDaMouStanceValueChangedListener>(Owner);
			Comp->OnStanceValueChanged.AddDynamic(ValueListener, &UDaMouStanceValueChangedListener::HandleValueChanged);
			return true;
		}

		int32 ValueChangedCount() const { return ValueListener ? ValueListener->ValueChangedCount : 0; }
		float LastNewValue() const { return ValueListener ? ValueListener->LastNewValue : 0.f; }
		float LastChange() const { return ValueListener ? ValueListener->LastChange : 0.f; }

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 攻势伤害加成（State=High → 1.20）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceDamageModifierHighTest,
	"DaMou.Combat.Stance.CombatIntegration.DamageModifierHigh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceDamageModifierHighTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// State=High (Value>=70)
	H.Comp->SetStanceValue(80.f);
	TestEqual(TEXT("High stance modifier"), H.Comp->GetStanceDamageModifier(), 1.20f);
	TestEqual(TEXT("Final damage 50×1.2=60"), H.Comp->GetFinalDamage(50.f), 60.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 守势伤害惩罚（State=Low → 0.90）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceDamageModifierLowTest,
	"DaMou.Combat.Stance.CombatIntegration.DamageModifierLow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceDamageModifierLowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// State=Low (Value<30)
	H.Comp->SetStanceValue(20.f);
	TestEqual(TEXT("Low stance modifier"), H.Comp->GetStanceDamageModifier(), 0.90f);
	TestEqual(TEXT("Final damage 50×0.9=45"), H.Comp->GetFinalDamage(50.f), 45.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 均衡无修正（State=Mid → 1.00）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceDamageModifierMidTest,
	"DaMou.Combat.Stance.CombatIntegration.DamageModifierMid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceDamageModifierMidTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// State=Mid (30<=Value<70)
	H.Comp->SetStanceValue(50.f);
	TestEqual(TEXT("Mid stance modifier"), H.Comp->GetStanceDamageModifier(), 1.00f);
	TestEqual(TEXT("Final damage 50×1.0=50"), H.Comp->GetFinalDamage(50.f), 50.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 架势状态边界伤害修正（刚好 70=High, 刚好 30=Mid）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceDamageModifierBoundaryTest,
	"DaMou.Combat.Stance.CombatIntegration.DamageModifierBoundary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceDamageModifierBoundaryTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Value=70 → High
	H.Comp->SetStanceValue(70.f);
	TestEqual(TEXT("Modifier at 70"), H.Comp->GetStanceDamageModifier(), 1.20f);

	// Value=69 → Mid
	H.Comp->SetStanceValue(69.f);
	TestEqual(TEXT("Modifier at 69"), H.Comp->GetStanceDamageModifier(), 1.00f);

	// Value=30 → Mid
	H.Comp->SetStanceValue(30.f);
	TestEqual(TEXT("Modifier at 30"), H.Comp->GetStanceDamageModifier(), 1.00f);

	// Value=29 → Low
	H.Comp->SetStanceValue(29.f);
	TestEqual(TEXT("Modifier at 29"), H.Comp->GetStanceDamageModifier(), 0.90f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: UI 广播触发（ApplyStanceChange → OnStanceValueChanged）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceValueChangedBroadcastTest,
	"DaMou.Combat.Stance.CombatIntegration.ValueChangedBroadcast",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceValueChangedBroadcastTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 架势+15
	H.Comp->ApplyStanceChange(15.f);

	TestEqual(TEXT("ValueChanged broadcast fired"), H.ValueChangedCount(), 1);
	TestEqual(TEXT("NewValue after +15"), H.LastNewValue(), 65.0f);
	TestEqual(TEXT("Change is +15"), H.LastChange(), 15.0f);

	// 架势-20
	H.Comp->ApplyStanceChange(-20.f);

	TestEqual(TEXT("Second broadcast fired"), H.ValueChangedCount(), 2);
	TestEqual(TEXT("NewValue after -20"), H.LastNewValue(), 45.0f);
	TestEqual(TEXT("Change is -20"), H.LastChange(), -20.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6: 高伤害值计算（验证大数值不会溢出）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceDamageModifierLargeValueTest,
	"DaMou.Combat.Stance.CombatIntegration.DamageModifierLargeValue",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceDamageModifierLargeValueTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceCombatIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// High 架势，大量伤害
	H.Comp->SetStanceValue(80.f);
	TestEqual(TEXT("Large damage 1000×1.2=1200"), H.Comp->GetFinalDamage(1000.f), 1200.0f);

	// Low 架势，大量伤害
	H.Comp->SetStanceValue(20.f);
	TestEqual(TEXT("Large damage 1000×0.9=900"), H.Comp->GetFinalDamage(1000.f), 900.0f);

	H.Teardown();
	return true;
}
