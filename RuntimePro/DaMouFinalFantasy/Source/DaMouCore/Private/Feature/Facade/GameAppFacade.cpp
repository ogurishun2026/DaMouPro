// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/GameAppFacade.h"
#include "Foundation/DaMouLog.h"

void UGameAppFacade::Initialize()
{
	UE_LOG(LogDaMouFacade, Log, TEXT("GameAppFacade::Initialize"));
}

void UGameAppFacade::Shutdown()
{
	UE_LOG(LogDaMouFacade, Log, TEXT("GameAppFacade::Shutdown"));
}
