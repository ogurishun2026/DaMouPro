// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameInstance/DaMouGameInstance.h"
#include "GameInstance/DaMouCoreSubsystem.h"

// 无 #if WITH_AUTOMATION_TESTS guard：本模块只挂 Editor target
// （见 ue-tests-macro-guard-trap memory）

//-----------------------------------------------------------------------------
// AC: UDaMouCoreSubsystem 在 GameInstance 创建时被自动注册并 Initialize
//
// 这个测试同时验证：
//   1. UDaMouGameInstance 能被构造（.uproject 配置正确）
//   2. 引擎反射自动发现 UGameInstanceSubsystem 派生类（不需要手动注册）
//   3. Initialize 跑过（bInitialized == true）
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouCoreSubsystemAutoRegisterTest,
	"DaMou.Core.Subsystem.AutoRegister",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouCoreSubsystemAutoRegisterTest::RunTest(const FString& Parameters)
{
	UObject* EngineOuter = GEngine ? static_cast<UObject*>(GEngine) : GetTransientPackage();
	UDaMouGameInstance* GI = NewObject<UDaMouGameInstance>(EngineOuter);
	TestNotNull(TEXT("UDaMouGameInstance constructed"), GI);
	if (!GI) { return false; }

	// UGameInstance::Init 由引擎调用以触发 Subsystem 注册，单元测试里手动调
	GI->Init();

	UDaMouCoreSubsystem* CoreSys = GI->GetSubsystem<UDaMouCoreSubsystem>();
	TestNotNull(TEXT("CoreSubsystem auto-registered"), CoreSys);
	if (CoreSys)
	{
		TestTrue(TEXT("CoreSubsystem::Initialize ran (bInitialized==true)"),
			CoreSys->IsInitialized());
	}

	GI->Shutdown();
	return true;
}
