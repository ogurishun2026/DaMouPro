// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "GameInstance/DaMouGameInstance.h"
#include "Foundation/DaMouLog.h"
#include "Feature/Facade/CombatFacade.h"
#include "Feature/Facade/ChapterFacade.h"
#include "Feature/Facade/DaMouSaveFacade.h"
#include "Feature/Facade/GameAppFacade.h"

void UDaMouGameInstance::Init()
{
	Super::Init();
	UE_LOG(LogDaMou, Log, TEXT("DaMouGameInstance::Init"));

	// 创建 Facade（ADR-0012）。后续剩余 Facade 跟着加。
	GameAppFacade = NewObject<UGameAppFacade>(this);
	if (GameAppFacade)
	{
		GameAppFacade->Initialize();
	}

	CombatFacade = NewObject<UCombatFacade>(this);
	if (CombatFacade)
	{
		CombatFacade->Initialize();
	}

	ChapterFacade = NewObject<UChapterFacade>(this);
	if (ChapterFacade)
	{
		ChapterFacade->Initialize();
	}

	SaveFacade = NewObject<UDaMouSaveFacade>(this);
	if (SaveFacade)
	{
		SaveFacade->Initialize();
	}
}

void UDaMouGameInstance::Shutdown()
{
	UE_LOG(LogDaMou, Log, TEXT("DaMouGameInstance::Shutdown"));

	if (SaveFacade)
	{
		SaveFacade->Shutdown();
		SaveFacade = nullptr;
	}

	if (ChapterFacade)
	{
		ChapterFacade->Shutdown();
		ChapterFacade = nullptr;
	}

	if (CombatFacade)
	{
		CombatFacade->Shutdown();
		CombatFacade = nullptr;
	}

	if (GameAppFacade)
	{
		GameAppFacade->Shutdown();
		GameAppFacade = nullptr;
	}

	Super::Shutdown();
}
