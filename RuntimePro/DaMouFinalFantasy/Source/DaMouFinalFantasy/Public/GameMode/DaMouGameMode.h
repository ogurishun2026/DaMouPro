// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "DaMouGameMode.generated.h"

/**
 * 项目默认 GameMode。Story-001 范围内只做一件事：
 * 把默认 PlayerController 指向 ADaMouPlayerController，让输入框架在 PIE 里实际生效。
 */
UCLASS()
class DAMOUFINALFANTASY_API ADaMouGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADaMouGameMode();
};
