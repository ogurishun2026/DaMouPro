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
