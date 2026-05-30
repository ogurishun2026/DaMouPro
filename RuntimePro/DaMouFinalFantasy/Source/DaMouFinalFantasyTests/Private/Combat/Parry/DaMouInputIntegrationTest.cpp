// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Combat/Parry/DaMouInputIntegrationTest.h"
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"

// combat-parry-system Story-005 Input Integration 测试：窗口内/外输入 + 缓冲 + 硬直忽略。

namespace DaMouInputIntegrationTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouParryComponent* Comp = nullptr;
		UDaMouInputIntegrationTestListener* Listener = nullptr;

		bool Setup(bool bStrict = false)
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
			Comp->BufferDurationSec = 0.083f;  // 83ms

			Listener = NewObject<UDaMouInputIntegrationTestListener>(Owner);
			Comp->OnParrySuccess.AddDynamic(Listener, &UDaMouInputIntegrationTestListener::HandleSuccess);
			Comp->OnParryFailed.AddDynamic(Listener, &UDaMouInputIntegrationTestListener::HandleFailed);
			Comp->OnConsecutiveBumped.AddDynamic(Listener, &UDaMouInputIntegrationTestListener::HandleConsecutiveBumped);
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
// AC-1: 窗口内输入弹反成功（bStrictMode=true, 窗口内输入）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationStrictWindowHitTest,
	"DaMou.Combat.Parry.InputIntegration.StrictWindowHit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationStrictWindowHitTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup strict mode"), H.Setup(/*bStrict=*/true))) { return false; }

	// 窗口打开 @1.000s，持续到 1.167s
	H.Comp->OnParryWindowOpened(1.000f);

	// 窗口内输入 @1.050s
	H.Comp->OnParryInputStarted(1.050f, 1.050f);

	TestEqual(TEXT("Parry success"), H.SuccessCount(), 1);
	TestEqual(TEXT("No failure"), H.FailedCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 窗口外输入缓冲（非严苛模式，窗口外输入）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationBufferTest,
	"DaMou.Combat.Parry.InputIntegration.Buffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationBufferTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup lenient mode"), H.Setup(/*bStrict=*/false))) { return false; }

	// 窗口关闭状态下输入 @1.000s（窗口还没开）
	H.Comp->OnParryInputStarted(1.000f, 1.000f);

	// 严苛模式=false 时，立即判定失败但会缓冲输入
	TestEqual(TEXT("No immediate success"), H.SuccessCount(), 0);
	TestEqual(TEXT("No immediate failure broadcast"), H.FailedCount(), 0);

	// 窗口打开 @1.050s（83ms 内）
	H.Comp->OnParryWindowOpened(1.050f);

	// 缓冲输入被处理，成功
	TestEqual(TEXT("Parry success after window opens"), H.SuccessCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 窗口外输入失败（非严苛模式，83ms 内窗口未开）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationBufferFailedTest,
	"DaMou.Combat.Parry.InputIntegration.BufferFailed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationBufferFailedTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup lenient mode"), H.Setup(/*bStrict=*/false))) { return false; }

	// 窗口关闭状态下输入 @1.000s
	H.Comp->OnParryInputStarted(1.000f, 1.000f);

	// 83ms 后 Timer 触发，但窗口仍未开
	// ProcessBufferedInput 会被 Timer 调用，这里模拟 Timer 超时
	H.Comp->ProcessBufferedInput();

	// 缓冲过期，弹反失败
	TestEqual(TEXT("Parry failed after buffer expires"), H.FailedCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 硬直期间忽略输入
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationStunnedIgnoreTest,
	"DaMou.Combat.Parry.InputIntegration.StunnedIgnore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationStunnedIgnoreTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 设置硬直状态
	H.Comp->SetStunned(true);

	// 窗口打开
	H.Comp->OnParryWindowOpened(1.000f);

	// 硬直期间输入
	H.Comp->OnParryInputStarted(1.050f, 1.050f);

	// 输入被忽略，无成功也无失败
	TestEqual(TEXT("No success when stunned"), H.SuccessCount(), 0);
	TestEqual(TEXT("No failure when stunned"), H.FailedCount(), 0);

	// 解除硬直后可正常弹反
	H.Comp->SetStunned(false);
	H.Comp->OnParryInputStarted(1.060f, 1.060f);
	TestEqual(TEXT("Success after stun ends"), H.SuccessCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 多次弹反输入只处理第一次
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationMultipleIgnoreTest,
	"DaMou.Combat.Parry.InputIntegration.MultipleIgnore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationMultipleIgnoreTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup lenient mode"), H.Setup(/*bStrict=*/false))) { return false; }

	// 窗口关闭状态下第一次输入 @1.000s
	H.Comp->OnParryInputStarted(1.000f, 1.000f);
	TestEqual(TEXT("First input buffered"), H.SuccessCount(), 0);

	// 窗口关闭状态下第二次输入 @1.010s（忽略）
	H.Comp->OnParryInputStarted(1.010f, 1.010f);
	TestEqual(TEXT("Second input ignored"), H.SuccessCount(), 0);

	// 窗口打开 @1.050s，处理缓冲的第一次输入
	H.Comp->OnParryWindowOpened(1.050f);
	TestEqual(TEXT("Buffered input processed"), H.SuccessCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-6: 窗口关闭时清空缓冲
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputIntegrationWindowCloseClearBufferTest,
	"DaMou.Combat.Parry.InputIntegration.WindowCloseClearBuffer",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputIntegrationWindowCloseClearBufferTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputIntegrationTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup lenient mode"), H.Setup(/*bStrict=*/false))) { return false; }

	// 窗口关闭状态下输入 @1.000s
	H.Comp->OnParryInputStarted(1.000f, 1.000f);
	TestEqual(TEXT("Input buffered"), H.SuccessCount(), 0);

	// 窗口关闭（但之前没有打开过，所以没有 ProcessBufferedInput 被调用）
	H.Comp->OnParryWindowClosed(1.200f);

	// 窗口重新打开时，缓冲应该已清空
	H.Comp->OnParryWindowOpened(1.300f);

	// 没有缓冲输入被处理，无成功无失败
	TestEqual(TEXT("No success after buffer clear"), H.SuccessCount(), 0);
	TestEqual(TEXT("No failure after buffer clear"), H.FailedCount(), 0);

	H.Teardown();
	return true;
}
