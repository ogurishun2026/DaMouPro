// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "InputSystem/DaMouInputConfig.h"
#include "InputSystem/DaMouInputSubsystem.h"
#include "InputSystem/EInputContextType.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "InputCoreTypes.h"

// 不加 #if WITH_AUTOMATION_TESTS guard：本模块只挂在 Editor target
// (见 DaMouFinalFantasyEditor.Target.cs)，Shipping/Game 包根本不会编译此文件。
// UE 5.7 的 WITH_AUTOMATION_TESTS 在某些编译路径上会被覆盖为 0，
// 之前导致 IMPLEMENT_SIMPLE_AUTOMATION_TEST 创建的静态变量被 strip。

//-----------------------------------------------------------------------------
// Helpers
//-----------------------------------------------------------------------------
namespace DaMouInputTests
{
	static UDaMouInputConfig* BuildPopulatedConfig(UPackage* Outer)
	{
		// 使用接受 UPackage 的 NewObject 重载
		UDaMouInputConfig* Config = NewObject<UDaMouInputConfig>(GetTransientPackageAsObject(), NAME_None, RF_NoFlags, nullptr, false, nullptr, Outer);

		auto MakeIMC = [Outer]() -> UInputMappingContext*
		{
			return NewObject<UInputMappingContext>(GetTransientPackageAsObject(), NAME_None, RF_NoFlags, nullptr, false, nullptr, Outer);
		};
		auto MakeIA = [Outer]() -> UInputAction*
		{
			return NewObject<UInputAction>(GetTransientPackageAsObject(), NAME_None, RF_NoFlags, nullptr, false, nullptr, Outer);
		};

		Config->Contexts = {
			{ EInputContextType::Menu,        MakeIMC(), 0 },
			{ EInputContextType::Dialogue,    MakeIMC(), 0 },
			{ EInputContextType::Combat,      MakeIMC(), 0 },
			{ EInputContextType::Exploration, MakeIMC(), 0 },
		};

		Config->MoveAction     = MakeIA();
		Config->AttackAction   = MakeIA();
		Config->ParryAction    = MakeIA();
		Config->DodgeAction    = MakeIA();
		Config->SelectAction   = MakeIA();
		Config->NavigateAction = MakeIA();
		Config->ConfirmAction  = MakeIA();
		Config->CancelAction   = MakeIA();

		return Config;
	}

	/** TestEqual 没有 enum class 重载，显式转 int32 */
	FORCEINLINE int32 AsInt(EInputContextType V) { return static_cast<int32>(V); }
	FORCEINLINE int32 AsInt(EInputDevice V)      { return static_cast<int32>(V); }
}

//-----------------------------------------------------------------------------
// AC-1: Context priority — 4 种 Context 都有默认优先级，且顺序正确
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputContextPriorityTest,
	"DaMou.Input.Story001.ContextPriority",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputContextPriorityTest::RunTest(const FString& Parameters)
{
	// ADR-0001 定义：Menu=1 (最高), Dialogue=2, Combat=3, Exploration=4 (最低)
	TestEqual(TEXT("Menu priority"),        DaMouInput::GetContextPriority(EInputContextType::Menu),        1);
	TestEqual(TEXT("Dialogue priority"),    DaMouInput::GetContextPriority(EInputContextType::Dialogue),    2);
	TestEqual(TEXT("Combat priority"),      DaMouInput::GetContextPriority(EInputContextType::Combat),      3);
	TestEqual(TEXT("Exploration priority"), DaMouInput::GetContextPriority(EInputContextType::Exploration), 4);

	TestTrue(TEXT("Menu > Dialogue"),
		DaMouInput::GetContextPriority(EInputContextType::Menu) <
		DaMouInput::GetContextPriority(EInputContextType::Dialogue));
	TestTrue(TEXT("Combat > Exploration"),
		DaMouInput::GetContextPriority(EInputContextType::Combat) <
		DaMouInput::GetContextPriority(EInputContextType::Exploration));

	return true;
}

//-----------------------------------------------------------------------------
// AC-2: Config 验证 — 完整配置通过，缺失 Context 或 IA 拒绝
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputConfigValidationTest,
	"DaMou.Input.Story001.ConfigValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputConfigValidationTest::RunTest(const FString& Parameters)
{
	UDaMouInputConfig* Good = DaMouInputTests::BuildPopulatedConfig(GetTransientPackage());
	FString ErrorMsg;
	TestTrue(TEXT("Populated config is valid"), Good->IsValidConfig(ErrorMsg));
	TestTrue(TEXT("No error message on valid"), ErrorMsg.IsEmpty());

	// 查找已存在 Context
	TestNotNull(TEXT("FindContext(Combat) returns non-null"),
		Good->FindContext(EInputContextType::Combat));

	// 少一个 Context 应该失败
	UDaMouInputConfig* Missing = DaMouInputTests::BuildPopulatedConfig(GetTransientPackage());
	Missing->Contexts.Pop();
	FString MissingError;
	TestFalse(TEXT("Missing context fails validation"), Missing->IsValidConfig(MissingError));
	TestFalse(TEXT("Missing context produces error message"), MissingError.IsEmpty());

	// 少一个必需 IA 应该失败
	UDaMouInputConfig* NoParry = DaMouInputTests::BuildPopulatedConfig(GetTransientPackage());
	NoParry->ParryAction = nullptr;
	FString ParryError;
	TestFalse(TEXT("Null ParryAction fails validation"), NoParry->IsValidConfig(ParryError));

	return true;
}

//-----------------------------------------------------------------------------
// AC-3: 优先级覆盖 — 默认值生效；Override > 0 时 Override 生效
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputConfigPriorityOverrideTest,
	"DaMou.Input.Story001.PriorityOverride",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputConfigPriorityOverrideTest::RunTest(const FString& Parameters)
{
	UDaMouInputConfig* Config = DaMouInputTests::BuildPopulatedConfig(GetTransientPackage());

	// 默认值（Override = 0）→ 返回命名空间常量
	TestEqual(TEXT("Combat uses default priority when override=0"),
		Config->GetEffectivePriority(EInputContextType::Combat), 3);

	// 设置 Override → 返回 Override
	Config->Contexts[2].PriorityOverride = 99;
	TestEqual(TEXT("Combat uses override when override>0"),
		Config->GetEffectivePriority(EInputContextType::Combat), 99);

	return true;
}

//-----------------------------------------------------------------------------
// AC-4: 设备检测纯函数 — FKey → EInputDevice 映射正确
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputDeviceDetectionTest,
	"DaMou.Input.Story001.DeviceDetection",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputDeviceDetectionTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputTests;

	TestEqual(TEXT("Keyboard A -> Keyboard"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(EKeys::A)),
		AsInt(EInputDevice::Keyboard));
	TestEqual(TEXT("SpaceBar -> Keyboard"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(EKeys::SpaceBar)),
		AsInt(EInputDevice::Keyboard));

	TestEqual(TEXT("LeftMouseButton -> Mouse"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(EKeys::LeftMouseButton)),
		AsInt(EInputDevice::Mouse));

	TestEqual(TEXT("Gamepad_FaceButton_Bottom -> Gamepad"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(EKeys::Gamepad_FaceButton_Bottom)),
		AsInt(EInputDevice::Gamepad));
	TestEqual(TEXT("Gamepad_LeftX -> Gamepad"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(EKeys::Gamepad_LeftX)),
		AsInt(EInputDevice::Gamepad));

	TestEqual(TEXT("Invalid FKey -> Unknown"),
		AsInt(FDaMouInputDeviceTracker::DetectDeviceFromKey(FKey())),
		AsInt(EInputDevice::Unknown));

	return true;
}

//-----------------------------------------------------------------------------
// AC-5: Tracker 状态机 — Notify 在设备变化时返回 true 并提供迁移前后值
//-----------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDaMouInputDeviceTrackerTest,
	"DaMou.Input.Story001.DeviceTracker",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDaMouInputDeviceTrackerTest::RunTest(const FString& Parameters)
{
	using namespace DaMouInputTests;

	FDaMouInputDeviceTracker Tracker;
	EInputDevice Prev = EInputDevice::Unknown;
	EInputDevice New  = EInputDevice::Unknown;

	// 初始 Unknown → 第一次键盘输入应迁移
	TestTrue(TEXT("Unknown -> Keyboard transitions"), Tracker.Notify(EKeys::A, Prev, New));
	TestEqual(TEXT("Prev = Unknown"), AsInt(Prev), AsInt(EInputDevice::Unknown));
	TestEqual(TEXT("New = Keyboard"), AsInt(New),  AsInt(EInputDevice::Keyboard));
	TestEqual(TEXT("CurrentDevice = Keyboard"),
		AsInt(Tracker.CurrentDevice), AsInt(EInputDevice::Keyboard));

	// 同设备再按键 → 不迁移
	TestFalse(TEXT("Same device does not transition"),
		Tracker.Notify(EKeys::B, Prev, New));

	// 切手柄 → 迁移
	TestTrue(TEXT("Keyboard -> Gamepad transitions"),
		Tracker.Notify(EKeys::Gamepad_FaceButton_Bottom, Prev, New));
	TestEqual(TEXT("Prev = Keyboard"), AsInt(Prev), AsInt(EInputDevice::Keyboard));
	TestEqual(TEXT("New = Gamepad"),   AsInt(New),  AsInt(EInputDevice::Gamepad));

	// 无效键 → 不迁移
	TestFalse(TEXT("Invalid key does not transition"),
		Tracker.Notify(FKey(), Prev, New));
	TestEqual(TEXT("CurrentDevice unchanged after invalid"),
		AsInt(Tracker.CurrentDevice), AsInt(EInputDevice::Gamepad));

	return true;
}

// (无 #endif：测试代码不再有 #if guard)