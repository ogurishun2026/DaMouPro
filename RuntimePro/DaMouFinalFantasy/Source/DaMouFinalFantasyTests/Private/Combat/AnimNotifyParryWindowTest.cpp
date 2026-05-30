// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimNotifyQueue.h"
#include "Core/Combat/Parry/DaMouAnimNotifyState_ParryWindow.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"

// ADR-0003 AnimNotifyState_ParryWindow 桥接测试：
//   验证 NotifyBegin/NotifyEnd 能正确切换所在 Actor 上 ParryComponent 的窗口状态。
//   不需要真实动画资产 — 直接用空 EventReference 调 Notify API。

namespace DaMouAnimNotifyParryWindowTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		USkeletalMeshComponent* Mesh = nullptr;
		UDaMouParryComponent* Parry = nullptr;
		UDaMouAnimNotifyState_ParryWindow* Notify = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Mesh = NewObject<USkeletalMeshComponent>(Owner);
			Mesh->RegisterComponent();

			Parry = NewObject<UDaMouParryComponent>(Owner);
			Parry->RegisterComponent();
			Parry->bStrictMode = true;

			Notify = NewObject<UDaMouAnimNotifyState_ParryWindow>(Owner);
			return Notify != nullptr;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// NotifyBegin → ParryComponent 窗口开启
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAnimNotifyParryWindowBeginOpensWindowTest,
	"DaMou.Combat.AnimNotify.ParryWindow.BeginOpensWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAnimNotifyParryWindowBeginOpensWindowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAnimNotifyParryWindowTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	TestFalse(TEXT("初始窗口关闭"), H.Parry->IsParryWindowOpen());

	FAnimNotifyEventReference EventRef;
	H.Notify->NotifyBegin(H.Mesh, /*Animation*/nullptr, /*TotalDuration*/0.2f, EventRef);

	TestTrue(TEXT("NotifyBegin 后窗口开启"), H.Parry->IsParryWindowOpen());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// NotifyEnd → 窗口关闭
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAnimNotifyParryWindowEndClosesWindowTest,
	"DaMou.Combat.AnimNotify.ParryWindow.EndClosesWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAnimNotifyParryWindowEndClosesWindowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAnimNotifyParryWindowTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FAnimNotifyEventReference EventRef;
	H.Notify->NotifyBegin(H.Mesh, nullptr, 0.2f, EventRef);
	TestTrue(TEXT("窗口开启"), H.Parry->IsParryWindowOpen());

	H.Notify->NotifyEnd(H.Mesh, nullptr, EventRef);
	TestFalse(TEXT("NotifyEnd 后窗口关闭"), H.Parry->IsParryWindowOpen());

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// Owner 上没有 ParryComponent —— 不崩、不写状态
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAnimNotifyParryWindowNoComponentSafeTest,
	"DaMou.Combat.AnimNotify.ParryWindow.NoComponentSafe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAnimNotifyParryWindowNoComponentSafeTest::RunTest(const FString& Parameters)
{
	UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestTrue(TEXT("World"), World != nullptr)) { return false; }

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
	USkeletalMeshComponent* Mesh = NewObject<USkeletalMeshComponent>(Owner);
	Mesh->RegisterComponent();

	UDaMouAnimNotifyState_ParryWindow* Notify = NewObject<UDaMouAnimNotifyState_ParryWindow>(Owner);
	FAnimNotifyEventReference EventRef;

	// 应该静默返回，不崩
	Notify->NotifyBegin(Mesh, nullptr, 0.2f, EventRef);
	Notify->NotifyEnd(Mesh, nullptr, EventRef);

	TestTrue(TEXT("到此未崩即通过"), true);

	World->DestroyWorld(false);
	return true;
}

//-----------------------------------------------------------------------------
// MeshComp == nullptr —— 不崩
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAnimNotifyParryWindowNullMeshSafeTest,
	"DaMou.Combat.AnimNotify.ParryWindow.NullMeshSafe",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAnimNotifyParryWindowNullMeshSafeTest::RunTest(const FString& Parameters)
{
	UDaMouAnimNotifyState_ParryWindow* Notify = NewObject<UDaMouAnimNotifyState_ParryWindow>();
	FAnimNotifyEventReference EventRef;

	Notify->NotifyBegin(nullptr, nullptr, 0.2f, EventRef);
	Notify->NotifyEnd(nullptr, nullptr, EventRef);

	TestTrue(TEXT("nullptr 入参未崩"), true);
	return true;
}

//-----------------------------------------------------------------------------
// 完整闭环：NotifyBegin → 玩家输入 → 成功；NotifyEnd → 输入失败（严苛模式）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouAnimNotifyParryWindowFullLoopTest,
	"DaMou.Combat.AnimNotify.ParryWindow.FullLoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouAnimNotifyParryWindowFullLoopTest::RunTest(const FString& Parameters)
{
	using namespace DaMouAnimNotifyParryWindowTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	FAnimNotifyEventReference EventRef;

	// 1. 窗口未开启时按键 → 失败（用 EvaluateParry 纯函数确认）
	TestFalse(TEXT("窗口关闭时 evaluate false"),
		H.Parry->EvaluateParry(/*InputTime*/1.0f, /*Now*/1.0f));

	// 2. NotifyBegin 开窗 → EvaluateParry 在窗口内通过
	H.Notify->NotifyBegin(H.Mesh, nullptr, 0.2f, EventRef);
	TestTrue(TEXT("窗口开启后 evaluate true"),
		H.Parry->EvaluateParry(/*InputTime*/1.0f, /*Now*/1.0f));

	// 3. NotifyEnd 关窗 → 严苛模式下输入失败
	H.Notify->NotifyEnd(H.Mesh, nullptr, EventRef);
	TestFalse(TEXT("窗口关闭后 evaluate false（严苛）"),
		H.Parry->EvaluateParry(/*InputTime*/2.0f, /*Now*/2.0f));

	H.Teardown();
	return true;
}
