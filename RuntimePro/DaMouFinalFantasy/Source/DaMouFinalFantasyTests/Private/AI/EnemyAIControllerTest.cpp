// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/Controller/DaMouEnemyAIController.h"
#include "Core/Combat/AI/DaMouCurrentTargetComponent.h"
#include "AI/EnemyAIControllerTest.h"  // 测试派生 ADaMouTestEnemyAIController

// DaMouAI 模块骨架 + ADaMouEnemyAIController 占位测试。
// 验证 Possess 后能拿到 Character，类型化访问 helper 工作。

namespace DaMouEnemyAITests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		ADaMouEnemyCharacter* Char = nullptr;
		ADaMouEnemyAIController* AICtrl = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Char = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
			AICtrl = World->SpawnActor<ADaMouEnemyAIController>(ADaMouEnemyAIController::StaticClass(), Params);
			if (!Char || !AICtrl) { return false; }
			Char->DispatchBeginPlay();
			return true;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: Possess Character 后 GetControlledCharacter 返回正确实例
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAIControllerPossessTest,
	"DaMou.AI.EnemyAIController.PossessCharacter",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAIControllerPossessTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAITests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestNull(TEXT("AC-1 未 Possess 前 GetControlledCharacter=null"),
		H.AICtrl->GetControlledCharacter());

	H.AICtrl->Possess(H.Char);
	TestTrue(TEXT("AC-1 Possess 后取回同实例"),
		H.AICtrl->GetControlledCharacter() == H.Char);

	H.AICtrl->UnPossess();
	TestNull(TEXT("AC-1 UnPossess 后 GetControlledCharacter=null"),
		H.AICtrl->GetControlledCharacter());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Possess 非 DaMouCharacterBase 派生 Pawn → GetControlledCharacter=null（防御）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAIControllerNonDaMouPawnTest,
	"DaMou.AI.EnemyAIController.NonDaMouPawn",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAIControllerNonDaMouPawnTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAITests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// Spawn 个原生 APawn（非 DaMouCharacterBase 派生）
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APawn* RawPawn = H.World->SpawnActor<APawn>(APawn::StaticClass(), Params);
	if (!TestNotNull(TEXT("AC-2 RawPawn spawned"), RawPawn)) { H.Teardown(); return false; }

	H.AICtrl->Possess(RawPawn);
	// GetPawn 返回 RawPawn，但 Cast<ADaMouCharacterBase> 失败 → null
	TestNull(TEXT("AC-2 非 DaMou Pawn → GetControlledCharacter=null"),
		H.AICtrl->GetControlledCharacter());

	H.AICtrl->UnPossess();
	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3（audit I-5）: virtual hook OnControlledCharacterPossessed 被派生收到
//   用 ADaMouTestEnemyAIController（重写 hook，记录 PossessHookCount）。
//   Possess(DaMouCharacter) → hook +1；Possess(nonDaMouPawn) → hook 不动。
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAIControllerVirtualHookTest,
	"DaMou.AI.EnemyAIController.VirtualHook",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAIControllerVirtualHookTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), World)) { return false; }

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ADaMouEnemyCharacter* Char = World->SpawnActor<ADaMouEnemyCharacter>(ADaMouEnemyCharacter::StaticClass(), Params);
	ADaMouTestEnemyAIController* AICtrl = World->SpawnActor<ADaMouTestEnemyAIController>(ADaMouTestEnemyAIController::StaticClass(), Params);
	if (!TestNotNull(TEXT("Char"), Char) || !TestNotNull(TEXT("AICtrl"), AICtrl))
	{
		World->DestroyWorld(false);
		return false;
	}
	Char->DispatchBeginPlay();

	TestEqual(TEXT("AC-3 初始 hook=0"), AICtrl->PossessHookCount, 0);

	AICtrl->Possess(Char);
	TestEqual(TEXT("AC-3 Possess Character → hook +1"), AICtrl->PossessHookCount, 1);
	TestTrue(TEXT("AC-3 LastPossessedCharacter == Char"),
		AICtrl->LastPossessedCharacter.Get() == Char);

	AICtrl->UnPossess();

	// Possess 非 DaMou pawn — hook 不应触发
	APawn* RawPawn = World->SpawnActor<APawn>(APawn::StaticClass(), Params);
	AICtrl->Possess(RawPawn);
	TestEqual(TEXT("AC-3 非 DaMou Pawn → hook 不动"), AICtrl->PossessHookCount, 1);
	AICtrl->UnPossess();

	World->DestroyWorld(false);
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Possess Character 后自动挂 UDaMouCurrentTargetComponent；UnPossess 清空
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAIControllerAutoTargetCompTest,
	"DaMou.AI.EnemyAIController.AutoTargetComponent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAIControllerAutoTargetCompTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAITests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestNull(TEXT("AC-4 Possess 前 Pawn 上无 TargetComponent"),
		H.Char->FindComponentByClass<UDaMouCurrentTargetComponent>());

	H.AICtrl->Possess(H.Char);
	UDaMouCurrentTargetComponent* TargetComp = H.Char->FindComponentByClass<UDaMouCurrentTargetComponent>();
	TestNotNull(TEXT("AC-4 Possess 后自动挂 TargetComponent"), TargetComp);

	// 模拟 AI 设过目标，UnPossess 时应清空
	TargetComp->SetCurrentTarget(H.Char);  // 自指无所谓，只验证清空
	H.AICtrl->UnPossess();
	TestNull(TEXT("AC-4 UnPossess 后 Target 被清空"),
		TargetComp->GetCurrentTarget());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 死了的角色不再决策（DebugTickDecision 直接返回 false）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouEnemyAIControllerDeadStopsTest,
	"DaMou.AI.EnemyAIController.DeadStops",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouEnemyAIControllerDeadStopsTest::RunTest(const FString& Parameters)
{
	using namespace DaMouEnemyAITests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	H.AICtrl->Possess(H.Char);

	// 模拟死亡
	H.Char->NotifyDamageTaken(/*Amount=*/100.f, /*NewHealth=*/0.f, /*Instigator=*/nullptr);
	TestTrue(TEXT("AC-5 IsDead=true"), H.Char->IsDead());

	const bool bFired = H.AICtrl->DebugTickDecision(0.5f);
	TestFalse(TEXT("AC-5 死了不再触发攻击"), bFired);
	TestFalse(TEXT("AC-5 死了 HasTarget=false"), H.AICtrl->HasTarget());

	H.AICtrl->UnPossess();
	H.Teardown();
	return true;
}
