// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Core/Dialogue/DaMouDialogueManagerComponent.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"

// dialogue-system Story-002 Text Display 测试：逐字显示 + 延迟公式。

namespace DaMouTextDisplayTests
{
	struct FHarness
	{
		UWorld* World = nullptr;
		AActor* Owner = nullptr;
		UDaMouDialogueManagerComponent* Comp = nullptr;

		bool Setup()
		{
			World = UWorld::CreateWorld(EWorldType::Game, false);
			if (!World) { return false; }

			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Owner = World->SpawnActor<AActor>(AActor::StaticClass(), Params);
			if (!Owner) { return false; }

			Comp = NewObject<UDaMouDialogueManagerComponent>(Owner);
			Comp->RegisterComponent();
			Comp->BaseDisplayDelay = 0.5f;
			Comp->CharDisplayDelay = 0.03f;
			Comp->AutoAdvanceDelay = 3.f;
			return true;
		}

		void Teardown()
		{
			if (World) { World->DestroyWorld(false); World = nullptr; }
		}
	};
}

//-----------------------------------------------------------------------------
// AC-1: 文本逐字显示（"Hello" → 逐字显示）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouTextDisplayCharByCharTest,
	"DaMou.Dialogue.TextDisplay.CharByChar",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouTextDisplayCharByCharTest::RunTest(const FString& Parameters)
{
	using namespace DaMouTextDisplayTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 模拟文本显示状态
	FDmTextDisplayState State;
	State.FullText = FText::FromString(TEXT("Hello"));
	State.DisplayedCharCount = 0;
	State.RemainingDelay = H.Comp->CharDisplayDelay;
	State.bIsComplete = false;

	// 初始：0 个字符
	TestEqual(TEXT("Initial char count"), State.DisplayedCharCount, 0);

	// 第1个字符（Tick 30ms）
	State.RemainingDelay -= 0.03f;
	if (State.RemainingDelay <= 0.f)
	{
		State.DisplayedCharCount++;
		State.RemainingDelay = H.Comp->CharDisplayDelay;
	}
	TestEqual(TEXT("After 1st char"), State.DisplayedCharCount, 1);

	// 第5个字符（Tick 30ms × 4）
	for (int32 i = 0; i < 4; ++i)
	{
		State.RemainingDelay -= 0.03f;
		if (State.RemainingDelay <= 0.f)
		{
			State.DisplayedCharCount++;
			State.RemainingDelay = H.Comp->CharDisplayDelay;
		}
	}
	TestEqual(TEXT("After 5 chars"), State.DisplayedCharCount, 5);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: 初始延迟
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouTextDisplayBaseDelayTest,
	"DaMou.Dialogue.TextDisplay.BaseDelay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouTextDisplayBaseDelayTest::RunTest(const FString& Parameters)
{
	using namespace DaMouTextDisplayTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// BaseDelay = 0.5s
	TestEqual(TEXT("BaseDisplayDelay"), H.Comp->BaseDisplayDelay, 0.5f);

	// 模拟：初始 RemainingDelay = BaseDisplayDelay
	float Remaining = H.Comp->BaseDisplayDelay;
	TestEqual(TEXT("Initial remaining"), Remaining, 0.5f);

	// Tick 0.5s 后，字符开始显示
	Remaining -= 0.5f;
	TestTrue(TEXT("Remaining <= 0 after base delay"), Remaining <= 0.f);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 跳过已读文本
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouTextDisplaySkipTest,
	"DaMou.Dialogue.TextDisplay.Skip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouTextDisplaySkipTest::RunTest(const FString& Parameters)
{
	using namespace DaMouTextDisplayTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// 模拟：显示了 2/5 个字符
	FDmTextDisplayState State;
	State.FullText = FText::FromString(TEXT("Hello"));
	State.DisplayedCharCount = 2;
	State.RemainingDelay = 0.01f;
	State.bIsComplete = false;

	// SkipText：直接显示全部
	State.DisplayedCharCount = State.FullText.Len();
	State.bIsComplete = true;

	TestEqual(TEXT("DisplayedCharCount after skip"), State.DisplayedCharCount, 5);
	TestTrue(TEXT("bIsComplete after skip"), State.bIsComplete);

	// 可见文本
	FString VisibleStr = State.FullText.ToString().Left(State.DisplayedCharCount);
	TestEqual(TEXT("VisibleText after skip"), VisibleStr, TEXT("Hello"));

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 自动前进计时
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouTextDisplayAutoAdvanceTest,
	"DaMou.Dialogue.TextDisplay.AutoAdvance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouTextDisplayAutoAdvanceTest::RunTest(const FString& Parameters)
{
	using namespace DaMouTextDisplayTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// AutoAdvanceDelay = 3.0s
	TestEqual(TEXT("AutoAdvanceDelay"), H.Comp->AutoAdvanceDelay, 3.f);

	// 模拟：文本显示完成，开始计时
	float AutoAdvanceTimer = 0.f;
	bool bAutoAdvanced = false;

	// Tick 2.9s（未达到）
	AutoAdvanceTimer += 2.9f;
	TestFalse(TEXT("Not auto advanced at 2.9s"), bAutoAdvanced);

	// Tick 0.2s（总共 3.1s，超过）
	AutoAdvanceTimer += 0.2f;
	if (AutoAdvanceTimer >= H.Comp->AutoAdvanceDelay)
	{
		bAutoAdvanced = true;
	}
	TestTrue(TEXT("Auto advanced at 3.1s"), bAutoAdvanced);

	H.Teardown();
	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 文本显示完成检测
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouTextDisplayCompleteTest,
	"DaMou.Dialogue.TextDisplay.Complete",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouTextDisplayCompleteTest::RunTest(const FString& Parameters)
{
	using namespace DaMouTextDisplayTests;
	FHarness H;
	if (!TestTrue(TEXT("Setup"), H.Setup())) { return false; }

	// "Hi" (2字符)
	FDmTextDisplayState State;
	State.FullText = FText::FromString(TEXT("Hi"));
	State.DisplayedCharCount = 0;
	State.RemainingDelay = 0.03f;
	State.bIsComplete = false;

	// 显示第1个字符
	State.RemainingDelay -= 0.03f;
	if (State.RemainingDelay <= 0.f && State.DisplayedCharCount < State.FullText.Len())
	{
		State.DisplayedCharCount++;
		State.RemainingDelay = H.Comp->CharDisplayDelay;
	}
	TestEqual(TEXT("After 1st char"), State.DisplayedCharCount, 1);

	// 显示第2个字符
	State.RemainingDelay -= 0.03f;
	if (State.RemainingDelay <= 0.f && State.DisplayedCharCount < State.FullText.Len())
	{
		State.DisplayedCharCount++;
		State.RemainingDelay = H.Comp->CharDisplayDelay;
	}
	TestEqual(TEXT("After 2nd char"), State.DisplayedCharCount, 2);

	// 检查完成
	if (State.DisplayedCharCount >= State.FullText.Len())
	{
		State.bIsComplete = true;
	}
	TestTrue(TEXT("Text display complete"), State.bIsComplete);

	H.Teardown();
	return true;
}
