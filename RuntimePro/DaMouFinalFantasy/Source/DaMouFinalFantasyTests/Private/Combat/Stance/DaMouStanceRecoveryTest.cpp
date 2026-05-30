// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Stance/DaMouStanceSystemComponent.h"

// Story-002 Stance Recovery 集成测试：战斗/脱战/硬直 三状态恢复逻辑。

namespace DaMouStanceRecoveryTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouStanceSystemComponent* Comp = nullptr;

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
			return true;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 均衡状态恢复速度（Value=50, Mid, bIsInCombat=true → Tick(1.0) → 52.0）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceRecoveryMidTest,
	"DaMou.Combat.Stance.Recovery.Mid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceRecoveryMidTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceRecoveryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 均衡状态，Value=50
	H.Comp->SetStanceValue(50.f);
	H.Comp->SetInCombat(true);
	H.Comp->SetStunned(false);

	// Mid 状态，RecoveryMultiplier=1.0，无 level penalty
	// 期望：2.0 × 1.0 × 1.0 × 1.0 = 2.0
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Mid recovery after 1s"), H.Comp->GetStanceValue(), 52.0f);

	// 5秒后应为 50 + 2×5 = 60
	H.Comp->TickComponent(4.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Mid recovery after 5s"), H.Comp->GetStanceValue(), 60.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 攻势状态恢复速度（含惩罚：Value=80, High, bIsInCombat=true → Tick(1.0) → 81.4）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceRecoveryHighTest,
	"DaMou.Combat.Stance.Recovery.High",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceRecoveryHighTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceRecoveryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 攻势状态，Value=80
	H.Comp->SetStanceValue(80.f);
	H.Comp->SetInCombat(true);
	H.Comp->SetStunned(false);

	// High 状态 RecoveryMultiplier=0.5，level penalty=0.3（因为 Value>=70）
	// 期望：2.0 × 0.5 × (1-0.3) × 1.0 = 0.7
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("High recovery after 1s"), H.Comp->GetStanceValue(), 80.7f);

	// 5秒后应为 80 + 0.7×5 = 83.5
	H.Comp->TickComponent(4.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("High recovery after 5s"), H.Comp->GetStanceValue(), 83.5f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 守势状态恢复速度（Value=20, Low, bIsInCombat=true → Tick(1.0) → 23.0）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceRecoveryLowTest,
	"DaMou.Combat.Stance.Recovery.Low",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceRecoveryLowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceRecoveryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 守势状态，Value=20
	H.Comp->SetStanceValue(20.f);
	H.Comp->SetInCombat(true);
	H.Comp->SetStunned(false);

	// Low 状态 RecoveryMultiplier=1.5，无 level penalty（Value<70）
	// 期望：2.0 × 1.5 × 1.0 × 1.0 = 3.0
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Low recovery after 1s"), H.Comp->GetStanceValue(), 23.0f);

	// 5秒后应为 20 + 3×5 = 35
	H.Comp->TickComponent(4.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Low recovery after 5s"), H.Comp->GetStanceValue(), 35.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 脱战恢复×3.0（Value=50, bIsInCombat=false → Tick(1.0) → 56.0）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceRecoveryOutOfCombatTest,
	"DaMou.Combat.Stance.Recovery.OutOfCombat",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceRecoveryOutOfCombatTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceRecoveryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->SetStanceValue(50.f);
	H.Comp->SetInCombat(false);  // 脱战
	H.Comp->SetStunned(false);

	// 脱战：2.0 × 3.0 × 1.0 = 6.0
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Out-of-combat recovery after 1s"), H.Comp->GetStanceValue(), 56.0f);

	// 5秒后应为 50 + 6×5 = 80
	H.Comp->TickComponent(4.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Out-of-combat recovery after 5s"), H.Comp->GetStanceValue(), 80.0f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 硬直状态不恢复（Value=50, bIsStunned=true → Tick(1.0) → 50）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouStanceRecoveryStunnedTest,
	"DaMou.Combat.Stance.Recovery.Stunned",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouStanceRecoveryStunnedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouStanceRecoveryTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.Comp->SetStanceValue(50.f);
	H.Comp->SetInCombat(true);
	H.Comp->SetStunned(true);  // 硬直

	// 硬直期间 Tick 不恢复
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("No recovery when stunned"), H.Comp->GetStanceValue(), 50.0f);

	// 解除硬直后立即恢复
	H.Comp->SetStunned(false);
	H.Comp->TickComponent(1.0f, LEVELTICK_All, nullptr);
	TestEqual(TEXT("Recovery resumes after stun ends"), H.Comp->GetStanceValue(), 52.0f);

	H.Teardown();
	return true;
}
