// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Player/DaMouPlayerController.h"
#include "InputSystem/DaMouInputConfig.h"
#include "InputSystem/DaMouInputSubsystem.h"
#include "Engine/LocalPlayer.h"
#include "InputKeyEventArgs.h"

ADaMouPlayerController::ADaMouPlayerController()
{
	// Enhanced Input 下不再依赖 UInputComponent 虚函数热路径，
	// 保持默认 Tick 即可。
}

void ADaMouPlayerController::BeginPlay()
{
	Super::BeginPlay();

	UDaMouInputSubsystem* InputSubsystem = GetInputSubsystem();
	if (!InputSubsystem)
	{
		return;
	}

	if (UDaMouInputConfig* Config = DefaultInputConfig.LoadSynchronous())
	{
		InputSubsystem->SetInputConfig(Config);
	}
}

bool ADaMouPlayerController::InputKey(const FInputKeyEventArgs& EventArgs)
{
	// 上报原始按键用于设备检测；Enhanced Input 仍然走父类路径
	if (UDaMouInputSubsystem* InputSubsystem = GetInputSubsystem())
	{
		InputSubsystem->NotifyKeyInput(EventArgs.Key);
	}
	return Super::InputKey(EventArgs);
}

UDaMouInputSubsystem* ADaMouPlayerController::GetInputSubsystem() const
{
	const ULocalPlayer* LP = GetLocalPlayer();
	if (!LP)
	{
		return nullptr;
	}
	return LP->GetSubsystem<UDaMouInputSubsystem>();
}
