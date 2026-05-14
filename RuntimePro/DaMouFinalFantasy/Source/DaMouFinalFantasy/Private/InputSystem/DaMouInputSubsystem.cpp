// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "InputSystem/DaMouInputSubsystem.h"
#include "InputSystem/DaMouInputConfig.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "Engine/LocalPlayer.h"

DEFINE_LOG_CATEGORY_STATIC(LogDaMouInput, Log, All);

//-----------------------------------------------------------------------------
// Subsystem lifecycle
//-----------------------------------------------------------------------------

bool UDaMouInputSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	// 服务器端 / 无头进程不创建（LocalPlayerSubsystem 默认行为，这里显式化）
	return Super::ShouldCreateSubsystem(Outer);
}

void UDaMouInputSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	// 依赖 EnhancedInputLocalPlayerSubsystem：声明依赖，确保先初始化完成。
	Collection.InitializeDependency<UEnhancedInputLocalPlayerSubsystem>();

	UE_LOG(LogDaMouInput, Log, TEXT("DaMouInputSubsystem initialized"));
}

void UDaMouInputSubsystem::Deinitialize()
{
	UnloadAllMappingContexts();
	InputConfig = nullptr;
	bConfigValid = false;
	DeviceTracker = FDaMouInputDeviceTracker{};
	Super::Deinitialize();
}

//-----------------------------------------------------------------------------
// Config injection
//-----------------------------------------------------------------------------

void UDaMouInputSubsystem::SetInputConfig(UDaMouInputConfig* InConfig)
{
	if (InConfig == InputConfig)
	{
		return;
	}

	// 旧配置的 Context 先从 EnhancedInput 卸载
	UnloadAllMappingContexts();

	InputConfig = InConfig;
	bConfigValid = false;

	if (InputConfig == nullptr)
	{
		UE_LOG(LogDaMouInput, Warning, TEXT("SetInputConfig called with null"));
		return;
	}

	FString ValidationError;
	bConfigValid = InputConfig->IsValidConfig(ValidationError);
	if (!bConfigValid)
	{
		UE_LOG(LogDaMouInput, Error, TEXT("InputConfig invalid: %s"), *ValidationError);
		// 仍然尝试加载，允许部分可用
	}

	LoadAllMappingContexts();
}

//-----------------------------------------------------------------------------
// Context loading
//-----------------------------------------------------------------------------

UEnhancedInputLocalPlayerSubsystem* UDaMouInputSubsystem::GetEnhancedInput() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	if (!LP)
	{
		return nullptr;
	}
	return LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
}

void UDaMouInputSubsystem::LoadAllMappingContexts()
{
	LoadedContextCount = 0;

	if (!InputConfig)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* EnhancedInput = GetEnhancedInput();
	if (!EnhancedInput)
	{
		UE_LOG(LogDaMouInput, Error, TEXT("EnhancedInputLocalPlayerSubsystem not available"));
		return;
	}

	for (const FDaMouInputContextEntry& Entry : InputConfig->Contexts)
	{
		if (!Entry.MappingContext)
		{
			continue;
		}

		const int32 Priority = InputConfig->GetEffectivePriority(Entry.ContextType);
		// UE Enhanced Input: 数值越大优先级越高。GDD 里 1 最高，这里反转。
		const int32 EnginePriority = INT32_MAX - Priority;

		EnhancedInput->AddMappingContext(Entry.MappingContext, EnginePriority);
		++LoadedContextCount;

		UE_LOG(LogDaMouInput, Log, TEXT("Loaded context %s (priority=%d, engine=%d)"),
			*UEnum::GetValueAsString(Entry.ContextType), Priority, EnginePriority);
	}
}

void UDaMouInputSubsystem::UnloadAllMappingContexts()
{
	if (!InputConfig)
	{
		LoadedContextCount = 0;
		return;
	}

	if (UEnhancedInputLocalPlayerSubsystem* EnhancedInput = GetEnhancedInput())
	{
		for (const FDaMouInputContextEntry& Entry : InputConfig->Contexts)
		{
			if (Entry.MappingContext)
			{
				EnhancedInput->RemoveMappingContext(Entry.MappingContext);
			}
		}
	}

	LoadedContextCount = 0;
}

//-----------------------------------------------------------------------------
// Device detection (pure tracker)
//-----------------------------------------------------------------------------

EInputDevice FDaMouInputDeviceTracker::DetectDeviceFromKey(const FKey& Key)
{
	if (Key.IsGamepadKey())
	{
		return EInputDevice::Gamepad;
	}
	if (Key.IsMouseButton())
	{
		return EInputDevice::Mouse;
	}
	if (Key.IsValid())
	{
		return EInputDevice::Keyboard;
	}
	return EInputDevice::Unknown;
}

bool FDaMouInputDeviceTracker::Notify(const FKey& Key, EInputDevice& OutPrev, EInputDevice& OutNew)
{
	const EInputDevice NewDevice = DetectDeviceFromKey(Key);
	if (NewDevice == EInputDevice::Unknown || NewDevice == CurrentDevice)
	{
		return false;
	}
	OutPrev = CurrentDevice;
	OutNew  = NewDevice;
	CurrentDevice = NewDevice;
	return true;
}

//-----------------------------------------------------------------------------
// Subsystem notify (broadcasts on change)
//-----------------------------------------------------------------------------

void UDaMouInputSubsystem::NotifyKeyInput(const FKey& Key)
{
	EInputDevice PrevDevice = EInputDevice::Unknown;
	EInputDevice NewDevice  = EInputDevice::Unknown;
	if (!DeviceTracker.Notify(Key, PrevDevice, NewDevice))
	{
		return;
	}

	UE_LOG(LogDaMouInput, Log, TEXT("Input device changed: %s -> %s"),
		*UEnum::GetValueAsString(PrevDevice),
		*UEnum::GetValueAsString(NewDevice));

	OnInputDeviceChangedNative.Broadcast(PrevDevice, NewDevice);
	OnInputDeviceChanged.Broadcast(PrevDevice, NewDevice);
}

//-----------------------------------------------------------------------------
// Story-002: Context Switching
//-----------------------------------------------------------------------------

bool UDaMouInputSubsystem::IsPersistentContext(EInputContextType Context)
{
	return Context == EInputContextType::Combat
		|| Context == EInputContextType::Exploration;
}

void UDaMouInputSubsystem::SwitchContext(EInputContextType NewContext)
{
	if (NewContext == CurrentContext)
	{
		return;
	}

	// 进入 Menu/Dialogue 时，若当前是 persistent 状态，记入 Previous。
	// transient -> transient（如 Dialogue -> Menu）跳过 Save，让 Previous 保留更早的 persistent。
	const bool bEnteringTransient = !IsPersistentContext(NewContext);
	if (bEnteringTransient && IsPersistentContext(CurrentContext))
	{
		PreviousContext = CurrentContext;
	}

	const EInputContextType OldContext = CurrentContext;
	CurrentContext = NewContext;

	UE_LOG(LogDaMouInput, Log, TEXT("Context switched: %s -> %s (previous=%s)"),
		*UEnum::GetValueAsString(OldContext),
		*UEnum::GetValueAsString(NewContext),
		*UEnum::GetValueAsString(PreviousContext));

	OnInputContextChangedNative.Broadcast(OldContext, NewContext);
	OnInputContextChanged.Broadcast(OldContext, NewContext);
}

void UDaMouInputSubsystem::RestorePreviousContext()
{
	SwitchContext(PreviousContext);
}
