// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "GameInstance/DaMouGameInstance.h"
#include "Feature/Facade/GameAppFacade.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

//-----------------------------------------------------------------------------
// AC: UGameAppFacade 在 GameInstance Init 之后可访问，IsInChapter 默认 false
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
		TestFalse(TEXT("IsInChapter default = false"), Facade->IsInChapter());

		Facade->SetInChapter(true);
		TestTrue(TEXT("IsInChapter after SetInChapter(true)"), Facade->IsInChapter());
	}

	GI->Shutdown();

	// Shutdown 应清空引用
	TestNull(TEXT("GameAppFacade cleared after Shutdown"), GI->GetGameAppFacade());
	return true;
}
