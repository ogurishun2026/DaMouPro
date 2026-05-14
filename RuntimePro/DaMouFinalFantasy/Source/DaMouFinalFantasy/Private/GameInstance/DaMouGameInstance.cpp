// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "GameInstance/DaMouGameInstance.h"
#include "DaMouLog.h"

void UDaMouGameInstance::Init()
{
	Super::Init();
	UE_LOG(LogDaMou, Log, TEXT("DaMouGameInstance::Init"));

	// 此处不主动 GetSubsystem<>() —— UGameInstanceSubsystem 由引擎自动注册并
	// 在 Init() 之后调用各自的 Initialize()。如需在 GameInstance 这里订阅其
	// 信号，应在它们都注册完之后（PostLoadCallback 或第一次 Tick）。
}

void UDaMouGameInstance::Shutdown()
{
	UE_LOG(LogDaMou, Log, TEXT("DaMouGameInstance::Shutdown"));
	Super::Shutdown();
}
