// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Feature/Facade/DaMouFacadeBase.h"
#include "Core/StateMachine/GameFlowStateMachine.h"
#include "GameAppFacade.generated.h"

/**
 * GameApp Facade（ADR-0012）— 应用级控制入口。
 *
 * 职责：
 *   - 持有并暴露 FDaMouGameFlowStateMachine（ADR-0013 P0）
 *   - 暂停 / 恢复
 *   - 应用级状态查询（是否在章节中、当前 flow 状态）
 *
 * 不持有业务状态（章节具体内容归 ChapterFacade，存档归 SaveFacade）。
 */
UCLASS(BlueprintType)
class DAMOUCORE_API UGameAppFacade : public UDaMouFacadeBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual FName GetFacadeName() const override { return TEXT("GameApp"); }

	/** 当前是否在章节流程中（InChapter 或 Paused） */
	UFUNCTION(BlueprintPure, Category = "DaMou|GameApp")
	bool IsInChapter() const;

	UFUNCTION(BlueprintPure, Category = "DaMou|GameApp")
	bool IsPaused() const;

	//~ GameFlow control（蓝图可调）

	/** Boot → Loading：启动完成开始加载主菜单 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool BeginLoading();

	/** Loading → MainMenu：加载完成 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool GoToMainMenu();

	/** Loading → InChapter（菜单点开始）；Paused → InChapter（恢复） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool EnterChapter();

	/** InChapter → Paused */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool Pause();

	/** Paused → InChapter（同 EnterChapter，但语义更清晰） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool Resume();

	/** 任意 → Quitting（仅 Boot/MainMenu/InChapter 直接合法；Loading/Paused 需先转出） */
	UFUNCTION(BlueprintCallable, Category = "DaMou|GameApp")
	bool Quit();

	/** 调试用：返回当前 flow 状态名 */
	UFUNCTION(BlueprintPure, Category = "DaMou|GameApp")
	FString GetCurrentFlowStateName() const;

	/** C++ 侧访问内部状态机（不暴露给蓝图，避免越层调用） */
	FDaMouGameFlowStateMachine& GetFlow() { return Flow; }

private:
	FDaMouGameFlowStateMachine Flow;
};
