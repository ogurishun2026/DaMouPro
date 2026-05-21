// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/ParryComponentTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"

// Story-003 Parry Component 集成测试：窗口生命周期 + 严苛/非严苛 + 信号广播。

namespace DaMouParryComponentTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouParryComponent* Comp = nullptr;
		UDaMouParryTestListener* Listener = nullptr;

		bool Setup(bool bStrict)
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Comp = NewObject<UDaMouParryComponent>(Owner);
			Comp->RegisterComponent();
			Comp->bStrictMode = bStrict;

			Listener = NewObject<UDaMouParryTestListener>(Owner);
			Comp->OnParrySuccess.AddDynamic(Listener, &UDaMouParryTestListener::HandleSuccess);
			Comp->OnParryFailed.AddDynamic(Listener, &UDaMouParryTestListener::HandleFailed);
			return true;
		}

		int32 SuccessCount() const { return Listener ? Listener->SuccessCount : 0; }
		int32 FailedCount() const  { return Listener ? Listener->FailedCount  : 0; }

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// 窗口开启 → 输入命中 → Success 信号
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentSuccessSignalTest,
	"DaMou.Combat.Parry.SuccessSignal",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentSuccessSignalTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }

	H.Comp->OnParryWindowOpened(1.000f);
	TestTrue(TEXT("Window opened"), H.Comp->IsParryWindowOpen());

	// Input @1.05s, now=1.05s → 命中 + Success
	H.Comp->OnParryInputStarted(1.050f, 1.050f);
	TestEqual(TEXT("Success counter"), H.SuccessCount(), 1);
	TestEqual(TEXT("Failed counter"), H.FailedCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 窗口未开启 → 输入失败（严苛模式）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentFailedNoWindowTest,
	"DaMou.Combat.Parry.FailedNoWindow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentFailedNoWindowTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }

	H.Comp->OnParryInputStarted(1.000f, 1.000f);
	TestEqual(TEXT("Success=0"), H.SuccessCount(), 0);
	TestEqual(TEXT("Failed=1"),  H.FailedCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 窗口关闭 + 严苛模式 → input 立刻失败（不缓冲）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentStrictNoBufferTest,
	"DaMou.Combat.Parry.StrictNoBuffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentStrictNoBufferTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }

	H.Comp->OnParryWindowOpened(1.000f);
	H.Comp->OnParryWindowClosed(1.050f);

	H.Comp->OnParryInputStarted(1.075f, 1.100f);
	TestEqual(TEXT("严苛失败"), H.FailedCount(), 1);
	TestEqual(TEXT("无 Success"), H.SuccessCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 非严苛模式 → 窗口已关但 input 在 buffer 范围内 + 输入时刻仍在窗口 → 通过
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentLenientBufferTest,
	"DaMou.Combat.Parry.LenientBuffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentLenientBufferTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/false))) { return false; }

	H.Comp->OnParryWindowOpened(1.000f);
	H.Comp->OnParryWindowClosed(1.100f);

	// InputTime = 1.05s（在窗口内），now=1.15s（窗口已关，但 input 落在窗口内）
	H.Comp->OnParryInputStarted(1.050f, 1.150f);
	TestEqual(TEXT("非严苛 input 在窗口内 → 成功"), H.SuccessCount(), 1);

	H.Teardown();
	return true;
}
