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
			Comp->OnConsecutiveBumped.AddDynamic(Listener, &UDaMouParryTestListener::HandleConsecutiveBumped);
			return true;
		}

		int32 SuccessCount() const { return Listener ? Listener->SuccessCount : 0; }
		int32 FailedCount() const  { return Listener ? Listener->FailedCount  : 0; }
		int32 BumpedCount() const  { return Listener ? Listener->BumpedCount  : 0; }
		int32 LastConsecutive() const { return Listener ? Listener->LastConsecutive : 0; }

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

//-----------------------------------------------------------------------------
// 连续弹反计数：每次成功 +1，OnConsecutiveBumped 广播 NewCount
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentConsecutiveBumpTest,
	"DaMou.Combat.Parry.ConsecutiveBump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentConsecutiveBumpTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }

	TestEqual(TEXT("初始 ConsecutiveCount=0"), H.Comp->GetConsecutiveCount(), 0);

	// 第一次成功
	H.Comp->OnParryWindowOpened(1.0f);
	H.Comp->OnParryInputStarted(1.0f, 1.0f);
	TestEqual(TEXT("成功 1 次后 count=1"), H.Comp->GetConsecutiveCount(), 1);
	TestEqual(TEXT("Bumped 1 次"), H.BumpedCount(), 1);
	TestEqual(TEXT("LastConsecutive=1"), H.LastConsecutive(), 1);

	// 第二次成功（在 timeout 内）
	H.Comp->OnParryWindowClosed(1.1f);
	H.Comp->OnParryWindowOpened(2.0f);
	H.Comp->OnParryInputStarted(2.0f, 2.0f);
	TestEqual(TEXT("成功 2 次后 count=2"), H.Comp->GetConsecutiveCount(), 2);
	TestEqual(TEXT("Bumped 2 次"), H.BumpedCount(), 2);
	TestEqual(TEXT("LastConsecutive=2"), H.LastConsecutive(), 2);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// 失败立即 reset combo（即使在 timeout 内）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentConsecutiveResetOnFailTest,
	"DaMou.Combat.Parry.ConsecutiveResetOnFail",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentConsecutiveResetOnFailTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }

	// 累 2 次成功
	H.Comp->OnParryWindowOpened(1.0f);
	H.Comp->OnParryInputStarted(1.0f, 1.0f);
	H.Comp->OnParryWindowClosed(1.1f);
	H.Comp->OnParryWindowOpened(2.0f);
	H.Comp->OnParryInputStarted(2.0f, 2.0f);
	TestEqual(TEXT("count=2"), H.Comp->GetConsecutiveCount(), 2);

	// 关窗后立即按键失败 — combo 应 reset
	H.Comp->OnParryWindowClosed(2.1f);
	H.Comp->OnParryInputStarted(2.5f, 2.5f);
	TestEqual(TEXT("失败后 count=0"), H.Comp->GetConsecutiveCount(), 0);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// Timeout 超时 reset：距上次成功 > ConsecutiveTimeoutSec 时 RefreshConsecutive 清零
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentConsecutiveTimeoutTest,
	"DaMou.Combat.Parry.ConsecutiveTimeout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentConsecutiveTimeoutTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }
	H.Comp->ConsecutiveTimeoutSec = 3.f;

	// 累 1 次
	H.Comp->OnParryWindowOpened(1.0f);
	H.Comp->OnParryInputStarted(1.0f, 1.0f);
	TestEqual(TEXT("count=1"), H.Comp->GetConsecutiveCount(), 1);

	// timeout 内 RefreshConsecutive 不应 reset
	H.Comp->RefreshConsecutive(2.5f);
	TestEqual(TEXT("timeout 内 count=1"), H.Comp->GetConsecutiveCount(), 1);

	// 超过 timeout 后 RefreshConsecutive reset
	H.Comp->RefreshConsecutive(5.0f);  // 5.0 - 1.0 = 4.0 > 3.0
	TestEqual(TEXT("timeout 后 count=0"), H.Comp->GetConsecutiveCount(), 0);

	// reset 不广播 OnConsecutiveBumped — 验证只 bump 了一次
	TestEqual(TEXT("Bumped 仍 1（reset 不广播）"), H.BumpedCount(), 1);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// OnParryInputStarted 内部自动 RefreshConsecutive：超时后新成功的 count 从 1 开始
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouParryComponentConsecutiveAutoRefreshTest,
	"DaMou.Combat.Parry.ConsecutiveAutoRefresh",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouParryComponentConsecutiveAutoRefreshTest::RunTest(const FString& Parameters)
{
	using namespace DaMouParryComponentTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup(/*bStrict=*/true))) { return false; }
	H.Comp->ConsecutiveTimeoutSec = 3.f;

	// 累 2 次
	H.Comp->OnParryWindowOpened(1.0f);
	H.Comp->OnParryInputStarted(1.0f, 1.0f);
	H.Comp->OnParryWindowClosed(1.1f);
	H.Comp->OnParryWindowOpened(2.0f);
	H.Comp->OnParryInputStarted(2.0f, 2.0f);
	TestEqual(TEXT("count=2"), H.Comp->GetConsecutiveCount(), 2);

	// 关窗，超时 5s 后再开窗成功 — input 内部应先 refresh，count 从 1 重新开始
	H.Comp->OnParryWindowClosed(2.1f);
	H.Comp->OnParryWindowOpened(10.0f);
	H.Comp->OnParryInputStarted(10.0f, 10.0f);  // 10 - 2 = 8 > 3 timeout
	TestEqual(TEXT("超时后 count=1（不是 3）"), H.Comp->GetConsecutiveCount(), 1);
	TestEqual(TEXT("LastConsecutive=1"), H.LastConsecutive(), 1);

	H.Teardown();
	return true;
}
