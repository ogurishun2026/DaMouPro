// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/DaMouCoreSubsystem.h"
#include "Foundation/DaMouLog.h"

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
