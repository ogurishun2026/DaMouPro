// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "GameMode/DaMouGameMode.h"
#include "Player/DaMouPlayerController.h"

ADaMouGameMode::ADaMouGameMode()
{
	PlayerControllerClass = ADaMouPlayerController::StaticClass();
}
