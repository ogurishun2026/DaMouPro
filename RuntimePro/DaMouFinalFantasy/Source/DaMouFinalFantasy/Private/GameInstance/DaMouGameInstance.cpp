// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "GameInstance/DaMouGameInstance.h"
#include "Foundation/DaMouLog.h"
#include "Feature/Facade/CombatFacade.h"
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
		// DefaultDamageEffectClass 留空：本轮无 runtime GE 蓝图资产；蓝图项目
		// 在 Init 完后通过 GetCombatFacade()->SetDefaultDamageEffectClass(...) 注入。
		// 单测自己构造 GE class 注入。
	}
}

void UDaMouGameInstance::Shutdown()
{
	UE_LOG(LogDaMou, Log, TEXT("DaMouGameInstance::Shutdown"));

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
