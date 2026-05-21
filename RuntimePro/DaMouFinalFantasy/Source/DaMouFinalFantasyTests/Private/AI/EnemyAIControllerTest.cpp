// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Core/Character/DaMouEnemyCharacter.h"
#include "Core/Controller/DaMouEnemyAIController.h"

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
