// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "GameInstance/DaMouCoreSubsystem.h"
#include "DaMouLog.h"

void UDaMouCoreSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	bInitialized = true;
	UE_LOG(LogDaMou, Log, TEXT("DaMouCoreSubsystem::Initialize (GameInstance scope)"));
}

void UDaMouCoreSubsystem::Deinitialize()
{
	UE_LOG(LogDaMou, Log, TEXT("DaMouCoreSubsystem::Deinitialize"));
	bInitialized = false;
	Super::Deinitialize();
}
