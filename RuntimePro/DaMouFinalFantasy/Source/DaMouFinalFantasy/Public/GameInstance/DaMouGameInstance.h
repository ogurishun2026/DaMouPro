// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "DaMouGameInstance.generated.h"

class UGameAppFacade;
class UCombatFacade;
class UChapterFacade;
class UDaMouSaveFacade;

/**
 * 项目主 GameInstance。跨 World 持久（PIE / 切关卡都同一实例）。
 *
 * 职责（ADR-0011 / ADR-0012）：
 *   - 承载 GameInstanceSubsystem（SaveSystem / TimeSystem 等 — 引擎自动注册）
 *   - 持有 6 个 Facade（手动 NewObject，UPROPERTY 防 GC）
 *   - 提供项目级初始化/关闭钩子
 *
 * 配置：DefaultEngine.ini 的 [/Script/EngineSettings.GameMapsSettings]
 *   GameInstanceClass=/Script/DaMouFinalFantasy.DaMouGameInstance
 */
UCLASS()
class DAMOUFINALFANTASY_API UDaMouGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;

	/** 应用级 Facade 入口；蓝图可调 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Facade")
	UGameAppFacade* GetGameAppFacade() const { return GameAppFacade; }

	/** 战斗系统 Facade 入口（ADR-0014 §8 / ADR-0012 §8） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Facade")
	UCombatFacade* GetCombatFacade() const { return CombatFacade; }

	/** 章节生命周期 Facade 入口（ADR-0011 §DaMouWorld + ADR-0012 §8） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Facade")
	UChapterFacade* GetChapterFacade() const { return ChapterFacade; }

	/** 存档系统 Facade 入口（ADR-0014 §Negative + ADR-0012 §8） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Facade")
	UDaMouSaveFacade* GetSaveFacade() const { return SaveFacade; }

private:
	UPROPERTY()
	TObjectPtr<UGameAppFacade> GameAppFacade = nullptr;

	UPROPERTY()
	TObjectPtr<UCombatFacade> CombatFacade = nullptr;

	UPROPERTY()
	TObjectPtr<UChapterFacade> ChapterFacade = nullptr;

	UPROPERTY()
	TObjectPtr<UDaMouSaveFacade> SaveFacade = nullptr;
};
