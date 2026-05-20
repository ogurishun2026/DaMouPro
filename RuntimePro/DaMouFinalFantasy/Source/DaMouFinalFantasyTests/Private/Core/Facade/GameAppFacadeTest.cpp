// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "GameInstance/DaMouGameInstance.h"
#include "Feature/Facade/GameAppFacade.h"
#include "Core/StateMachine/GameFlowStateMachine.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

//-----------------------------------------------------------------------------
// AC: UGameAppFacade 在 GameInstance Init 后可访问，初始 flow 状态 = Boot
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameAppFacadeBootTest,
	"DaMou.Core.Facade.GameAppBoot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameAppFacadeBootTest::RunTest(const FString& Parameters)
{
	UObject* EngineOuter = GEngine ? static_cast<UObject*>(GEngine) : GetTransientPackage();
	UDaMouGameInstance* GI = NewObject<UDaMouGameInstance>(EngineOuter);
	TestNotNull(TEXT("UDaMouGameInstance constructed"), GI);
	if (!GI) { return false; }

	GI->Init();

	UGameAppFacade* Facade = GI->GetGameAppFacade();
	TestNotNull(TEXT("GameAppFacade created during Init"), Facade);

	if (Facade)
	{
		TestEqual(TEXT("GameAppFacade::GetFacadeName == GameApp"),
			Facade->GetFacadeName().ToString(), FString(TEXT("GameApp")));
		TestTrue(TEXT("Flow running after Initialize"),
			Facade->GetFlow().IsRunning());
		TestEqual(TEXT("Initial flow state = Boot"),
			static_cast<int32>(Facade->GetFlow().GetCurrentState()),
			static_cast<int32>(EDaMouGameFlowState::Boot));
		TestFalse(TEXT("IsInChapter default false (still in Boot)"),
			Facade->IsInChapter());
	}

	GI->Shutdown();
	TestNull(TEXT("GameAppFacade cleared after Shutdown"), GI->GetGameAppFacade());
	return true;
}

//-----------------------------------------------------------------------------
// AC: Facade 6 个 BlueprintCallable 动词正确转发到 Flow 状态机
//   覆盖 BeginLoading / GoToMainMenu / EnterChapter / Pause / Resume / Quit
//   合法路径：Boot→Loading→MainMenu→Loading→InChapter→Paused→InChapter→Quitting
//   非法路径：Boot→EnterChapter（直接） 应返回 false
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouGameAppFacadeForwardingTest,
	"DaMou.Core.Facade.GameAppForwarding",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouGameAppFacadeForwardingTest::RunTest(const FString& Parameters)
{
	UObject* EngineOuter = GEngine ? static_cast<UObject*>(GEngine) : GetTransientPackage();
	UDaMouGameInstance* GI = NewObject<UDaMouGameInstance>(EngineOuter);
	if (!GI) { return false; }
	GI->Init();

	UGameAppFacade* Facade = GI->GetGameAppFacade();
	if (!TestNotNull(TEXT("GameAppFacade exists"), Facade)) { GI->Shutdown(); return false; }

	auto AsInt = [](EDaMouGameFlowState S) { return static_cast<int32>(S); };

	// 起点：Boot
	TestEqual(TEXT("Start state = Boot"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Boot));

	// 非法转发：Boot→EnterChapter 应被状态机拒绝
	TestFalse(TEXT("Boot->EnterChapter rejected"), Facade->EnterChapter());
	TestEqual(TEXT("Still in Boot after illegal EnterChapter"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Boot));

	// 1. BeginLoading: Boot → Loading
	TestTrue(TEXT("BeginLoading accepted"), Facade->BeginLoading());
	TestEqual(TEXT("Now Loading"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Loading));
	TestFalse(TEXT("Loading is not InChapterFlow"), Facade->IsInChapter());
	TestFalse(TEXT("Loading is not Paused"), Facade->IsPaused());

	// 2. GoToMainMenu: Loading → MainMenu
	TestTrue(TEXT("GoToMainMenu accepted"), Facade->GoToMainMenu());
	TestEqual(TEXT("Now MainMenu"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::MainMenu));

	// MainMenu → Loading 经由 BeginLoading（典型菜单点开始游戏路径）
	TestTrue(TEXT("MainMenu->Loading via BeginLoading accepted"), Facade->BeginLoading());
	TestEqual(TEXT("Now Loading again"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Loading));

	// 3. EnterChapter: Loading → InChapter
	TestTrue(TEXT("EnterChapter accepted"), Facade->EnterChapter());
	TestEqual(TEXT("Now InChapter"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::InChapter));
	TestTrue(TEXT("IsInChapter=true"), Facade->IsInChapter());
	TestFalse(TEXT("IsPaused=false in chapter"), Facade->IsPaused());

	// 4. Pause: InChapter → Paused
	TestTrue(TEXT("Pause accepted"), Facade->Pause());
	TestEqual(TEXT("Now Paused"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Paused));
	TestTrue(TEXT("IsPaused=true"), Facade->IsPaused());
	TestTrue(TEXT("IsInChapter still true while Paused (still in chapter flow)"),
		Facade->IsInChapter());

	// 5. Resume: Paused → InChapter
	TestTrue(TEXT("Resume accepted"), Facade->Resume());
	TestEqual(TEXT("Now InChapter again"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::InChapter));
	TestFalse(TEXT("IsPaused=false after Resume"), Facade->IsPaused());

	// 6. Quit: InChapter → Quitting
	TestTrue(TEXT("Quit accepted"), Facade->Quit());
	TestEqual(TEXT("Now Quitting"),
		AsInt(Facade->GetFlow().GetCurrentState()), AsInt(EDaMouGameFlowState::Quitting));

	// Quitting 是终态：所有动词都应被拒
	TestFalse(TEXT("Quitting->BeginLoading rejected"), Facade->BeginLoading());
	TestFalse(TEXT("Quitting->EnterChapter rejected"), Facade->EnterChapter());

	// GetCurrentFlowStateName 与状态对齐
	TestEqual(TEXT("FlowStateName matches Quitting"),
		Facade->GetCurrentFlowStateName(), FString(TEXT("GameFlow.Quitting")));

	GI->Shutdown();
	return true;
}
