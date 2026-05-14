// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "InputSystem/DaMouInputSubsystem.h"
#include "InputSystem/EInputContextType.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂在 Editor target
// （见 ue-tests-macro-guard-trap，UE 5.7 该宏会被引擎头文件覆盖为 0）。

namespace DaMouModeSwitching
{
	static int32 AsInt(EInputContextType C) { return static_cast<int32>(C); }

	/**
	 * UDaMouInputSubsystem ClassWithin = ULocalPlayer（ULocalPlayerSubsystem 链）。
	 * ULocalPlayer ClassWithin = UEngine。要 NewObject 不触发 ensure，必须串好
	 * UEngine -> ULocalPlayer -> UDaMouInputSubsystem 这条 Outer 链。GEngine 在
	 * commandlet/PIE 上下文都已构造，可直接当 Outer。
	 */
	static UDaMouInputSubsystem* MakeSubsystem()
	{
		UObject* EngineOuter = GEngine ? static_cast<UObject*>(GEngine) : GetTransientPackage();
		ULocalPlayer* MockLP = NewObject<ULocalPlayer>(EngineOuter);
		return NewObject<UDaMouInputSubsystem>(MockLP);
	}
}

//-----------------------------------------------------------------------------
// AC-0: 默认状态 — Subsystem 新建时 Current=Previous=Exploration
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeDefaultTest,
	"DaMou.Input.Story002.Default",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeDefaultTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	TestEqual(TEXT("Default Current = Exploration"),
		AsInt(Sys->GetCurrentContext()),  AsInt(EInputContextType::Exploration));
	TestEqual(TEXT("Default Previous = Exploration"),
		AsInt(Sys->GetPreviousContext()), AsInt(EInputContextType::Exploration));
	return true;
}

//-----------------------------------------------------------------------------
// AC-1: Persistent → Persistent — Previous 不被更新
//   Exploration → Combat: Current = Combat, Previous 保持 Exploration
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModePersistentTest,
	"DaMou.Input.Story002.PersistentSwitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModePersistentTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	Sys->SwitchContext(EInputContextType::Combat);

	TestEqual(TEXT("Current = Combat"),
		AsInt(Sys->GetCurrentContext()),  AsInt(EInputContextType::Combat));
	TestEqual(TEXT("Previous unchanged (not entering transient)"),
		AsInt(Sys->GetPreviousContext()), AsInt(EInputContextType::Exploration));
	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Persistent → Transient — Previous 记录
//   Combat → Menu: Previous = Combat
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeSavePrevTest,
	"DaMou.Input.Story002.SavePrevious",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeSavePrevTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	Sys->SwitchContext(EInputContextType::Combat);
	Sys->SwitchContext(EInputContextType::Menu);

	TestEqual(TEXT("Current = Menu"),
		AsInt(Sys->GetCurrentContext()),  AsInt(EInputContextType::Menu));
	TestEqual(TEXT("Previous = Combat (saved on entering transient)"),
		AsInt(Sys->GetPreviousContext()), AsInt(EInputContextType::Combat));
	return true;
}

//-----------------------------------------------------------------------------
// AC-3: RestorePreviousContext — 退出菜单回到 Previous
//   Exploration → Menu → Restore: Current = Exploration
//   Combat → Menu → Restore: Current = Combat
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeRestoreTest,
	"DaMou.Input.Story002.RestorePrevious",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeRestoreTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	// Case A: Exploration -> Menu -> Restore => Exploration
	UDaMouInputSubsystem* A = MakeSubsystem();
	A->SwitchContext(EInputContextType::Menu);
	A->RestorePreviousContext();
	TestEqual(TEXT("A: Restore back to Exploration"),
		AsInt(A->GetCurrentContext()), AsInt(EInputContextType::Exploration));

	// Case B: Combat -> Menu -> Restore => Combat (AC-4 / 战斗优先)
	UDaMouInputSubsystem* B = MakeSubsystem();
	B->SwitchContext(EInputContextType::Combat);
	B->SwitchContext(EInputContextType::Menu);
	B->RestorePreviousContext();
	TestEqual(TEXT("B: Restore back to Combat (not Exploration)"),
		AsInt(B->GetCurrentContext()), AsInt(EInputContextType::Combat));

	return true;
}

//-----------------------------------------------------------------------------
// AC-4: Transient → Transient 不覆盖 Previous
//   Combat → Dialogue → Menu → Restore: 应回到 Combat（不是 Dialogue）
//   这是 spec line 35："战斗→对话→战斗，对话结束回 Combat" 的延伸
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeTransientChainTest,
	"DaMou.Input.Story002.TransientChainKeepsPrev",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeTransientChainTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	Sys->SwitchContext(EInputContextType::Combat);    // persistent
	Sys->SwitchContext(EInputContextType::Dialogue);  // 进 transient: Save Combat

	TestEqual(TEXT("After Combat->Dialogue, Previous = Combat"),
		AsInt(Sys->GetPreviousContext()), AsInt(EInputContextType::Combat));

	Sys->SwitchContext(EInputContextType::Menu);      // transient->transient: 跳过 Save
	TestEqual(TEXT("After Dialogue->Menu, Previous still = Combat (not Dialogue)"),
		AsInt(Sys->GetPreviousContext()), AsInt(EInputContextType::Combat));

	Sys->RestorePreviousContext();
	TestEqual(TEXT("Restore returns to Combat"),
		AsInt(Sys->GetCurrentContext()), AsInt(EInputContextType::Combat));

	return true;
}

//-----------------------------------------------------------------------------
// AC-5: 同 Context 切换 = no-op，不触发 broadcast
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeNoopTest,
	"DaMou.Input.Story002.SameContextNoop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeNoopTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	int32 BroadcastCount = 0;
	Sys->OnInputContextChangedNative.AddLambda(
		[&BroadcastCount](EInputContextType, EInputContextType)
		{
			++BroadcastCount;
		});

	Sys->SwitchContext(EInputContextType::Exploration);  // same as default
	TestEqual(TEXT("Same context: no broadcast"), BroadcastCount, 0);

	Sys->SwitchContext(EInputContextType::Combat);       // real change
	TestEqual(TEXT("Different context: broadcast fires"), BroadcastCount, 1);

	Sys->SwitchContext(EInputContextType::Combat);       // again same
	TestEqual(TEXT("Same context again: still 1"), BroadcastCount, 1);

	return true;
}

//-----------------------------------------------------------------------------
// AC-6: Broadcast 携带正确的 Prev/New 参数
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputModeBroadcastArgsTest,
	"DaMou.Input.Story002.BroadcastArgs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputModeBroadcastArgsTest::RunTest(const FString& Parameters)
{
	using namespace DaMouModeSwitching;

	UDaMouInputSubsystem* Sys = MakeSubsystem();
	EInputContextType LastPrev = EInputContextType::Count;
	EInputContextType LastNew  = EInputContextType::Count;
	Sys->OnInputContextChangedNative.AddLambda(
		[&LastPrev, &LastNew](EInputContextType P, EInputContextType N)
		{
			LastPrev = P;
			LastNew  = N;
		});

	Sys->SwitchContext(EInputContextType::Combat);
	TestEqual(TEXT("Prev = Exploration"), AsInt(LastPrev), AsInt(EInputContextType::Exploration));
	TestEqual(TEXT("New  = Combat"),      AsInt(LastNew),  AsInt(EInputContextType::Combat));

	Sys->SwitchContext(EInputContextType::Menu);
	TestEqual(TEXT("Prev = Combat"), AsInt(LastPrev), AsInt(EInputContextType::Combat));
	TestEqual(TEXT("New  = Menu"),   AsInt(LastNew),  AsInt(EInputContextType::Menu));

	return true;
}
