// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/LocalPlayerSubsystem.h"
#include "InputSystem/EInputContextType.h"
#include "DaMouInputSubsystem.generated.h"

class UDaMouInputConfig;
class UInputMappingContext;
class UEnhancedInputLocalPlayerSubsystem;
struct FKey;

UENUM(BlueprintType)
enum class EInputDevice : uint8
{
	Unknown		UMETA(DisplayName = "Unknown"),
	Keyboard	UMETA(DisplayName = "Keyboard"),
	Mouse		UMETA(DisplayName = "Mouse"),
	Gamepad		UMETA(DisplayName = "Gamepad")
};

/**
 * 纯 C++ 状态机，负责「哪个设备在用」的判定。抽出来的好处：
 *   1. 完全脱离 UObject，单元测试可直接 new。
 *   2. Subsystem 只做"注入 + 广播"，业务逻辑可在无引擎上下文下测试。
 */
struct DAMOUFINALFANTASY_API FDaMouInputDeviceTracker
{
	EInputDevice CurrentDevice = EInputDevice::Unknown;

	/** 从 FKey 推断设备类型（纯函数） */
	static EInputDevice DetectDeviceFromKey(const FKey& Key);

	/**
	 * 输入一个按键，若推断出的设备与当前设备不同，则更新并返回 true，
	 * 同时通过 OutPrev/OutNew 返回迁移前后的值。设备为 Unknown（无效按键）会忽略。
	 */
	bool Notify(const FKey& Key, EInputDevice& OutPrev, EInputDevice& OutNew);
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnInputDeviceChanged,
	EInputDevice, PreviousDevice,
	EInputDevice, NewDevice);

/** 原生版本的同一事件，支持 lambda/AddRaw/AddUObject，用于 C++ 端订阅和测试 */
DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnInputDeviceChangedNative,
	EInputDevice /*PreviousDevice*/,
	EInputDevice /*NewDevice*/);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnInputContextChanged,
	EInputContextType, PreviousContext,
	EInputContextType, NewContext);

DECLARE_MULTICAST_DELEGATE_TwoParams(
	FOnInputContextChangedNative,
	EInputContextType /*PreviousContext*/,
	EInputContextType /*NewContext*/);

/**
 * 本项目输入系统入口。持有 DaMouInputConfig、初始化 4 个 Input Mapping Context、
 * 检测设备切换。Push/Pop 的运行期切换逻辑由 Story-002 实现。
 *
 * Scope: 每个 ULocalPlayer 一个实例（单机项目即单玩家）。
 */
UCLASS()
class DAMOUFINALFANTASY_API UDaMouInputSubsystem : public ULocalPlayerSubsystem
{
	GENERATED_BODY()

public:
	//~ USubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	//~ End USubsystem

	/**
	 * 注入配置资产。通常由 PlayerController 在 BeginPlay / SetupPlayerInputComponent
	 * 里调用。也可以留给 DefaultGame.ini 里的 CDO 配置后续扩展。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Input")
	void SetInputConfig(UDaMouInputConfig* InConfig);

	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	UDaMouInputConfig* GetInputConfig() const { return InputConfig; }

	/** 当前已加载到 EnhancedInput 的 Context 数量（加载失败会少于 4） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	int32 GetLoadedContextCount() const { return LoadedContextCount; }

	/** Config 是否通过 IsValidConfig 校验 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	bool IsConfigValid() const { return bConfigValid; }

	/** 当前活跃设备（最后一次输入来源） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	EInputDevice GetCurrentDevice() const { return DeviceTracker.CurrentDevice; }

	/**
	 * 由 PlayerController 在每次原始按键事件里调用，告诉 Subsystem 最近一次输入来自哪个设备。
	 * Subsystem 委托给 DeviceTracker 判断，不同则广播 OnInputDeviceChanged。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Input")
	void NotifyKeyInput(const FKey& Key);

	/** 设备切换广播（蓝图可订阅） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Input")
	FOnInputDeviceChanged OnInputDeviceChanged;

	/** 同一事件的 C++ 原生版本，支持 lambda / AddRaw / AddUObject */
	FOnInputDeviceChangedNative OnInputDeviceChangedNative;

	//-----------------------------------------------------------------------
	// Story-002: Context Switching
	//-----------------------------------------------------------------------

	/**
	 * 切换当前活跃 Context。
	 * 进入 Menu 或 Dialogue 时，若当前是 persistent 状态（Exploration/Combat），
	 * 自动把当前状态记入 PreviousContext。这样
	 *   Combat -> Dialogue -> Menu -> Restore  能正确回到 Combat
	 * （Dialogue 是 transient，进 Menu 时不会被记成 Previous）。
	 *
	 * 切换同步完成（≤0 帧）；同 Context 时为 no-op；广播 OnInputContextChanged。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Input")
	void SwitchContext(EInputContextType NewContext);

	/** 恢复 PreviousContext。典型用法：菜单/对话关闭时调用。 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Input")
	void RestorePreviousContext();

	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	EInputContextType GetCurrentContext() const { return CurrentContext; }

	UFUNCTION(BlueprintPure, Category = "DaMou|Input")
	EInputContextType GetPreviousContext() const { return PreviousContext; }

	/** Context 切换广播（蓝图可订阅） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Input")
	FOnInputContextChanged OnInputContextChanged;

	/** C++ 原生版本 */
	FOnInputContextChangedNative OnInputContextChangedNative;

	/** Persistent 判定：true 表示 ctx 是 Combat/Exploration（应被记入 Previous） */
	static bool IsPersistentContext(EInputContextType Context);

private:
	/** 把 Config 里所有 Context 按优先级加入 EnhancedInputLocalPlayerSubsystem */
	void LoadAllMappingContexts();

	/** 清空此 Subsystem 加载过的 Context */
	void UnloadAllMappingContexts();

	UEnhancedInputLocalPlayerSubsystem* GetEnhancedInput() const;

private:
	UPROPERTY(Transient)
	TObjectPtr<UDaMouInputConfig> InputConfig = nullptr;

	/** 当前已加入 EnhancedInput 的 Context 计数，用于测试/诊断 */
	int32 LoadedContextCount = 0;

	bool bConfigValid = false;

	FDaMouInputDeviceTracker DeviceTracker;

	/** Story-002: 当前活跃 Context（默认 Exploration） */
	EInputContextType CurrentContext = EInputContextType::Exploration;

	/** Story-002: 最近一个 persistent context（Save 时记录的目标） */
	EInputContextType PreviousContext = EInputContextType::Exploration;
};
