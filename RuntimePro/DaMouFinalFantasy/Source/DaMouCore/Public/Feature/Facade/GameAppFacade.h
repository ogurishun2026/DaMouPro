// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Feature/Facade/DaMouFacadeBase.h"
#include "GameAppFacade.generated.h"

/**
 * GameApp Facade（ADR-0012）— 应用级控制入口。
 *
 * 职责：
 *   - 退到主菜单 / 退出游戏
 *   - 暂停 / 恢复
 *   - 应用级状态查询（是否在章节中、是否暂停）
 *
 * 不持有业务状态（章节状态归 ChapterFacade，存档归 SaveFacade）。
 */
UCLASS(BlueprintType)
class DAMOUCORE_API UGameAppFacade : public UDaMouFacadeBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual FName GetFacadeName() const override { return TEXT("GameApp"); }

	/** 当前是否在章节中（vs MainMenu / Loading）。初版返回 false，等 ChapterFacade 接入后实现 */
	UFUNCTION(BlueprintPure, Category = "DaMou|GameApp")
	bool IsInChapter() const { return bInChapter; }

	/**
	 * 标记进入/离开章节。由 ChapterFacade 实现层在状态变化时调用，
	 * 让上层（UI 等）能直接问 GameAppFacade 而不必依赖 World/Chapter 细节。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	void SetInChapter(bool bInValue) { bInChapter = bInValue; }

private:
	bool bInChapter = false;
};
