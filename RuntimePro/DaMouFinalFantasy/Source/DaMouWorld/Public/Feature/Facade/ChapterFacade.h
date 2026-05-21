// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Feature/Facade/DaMouFacadeBase.h"
#include "Core/StateMachine/ChapterStateMachine.h"
#include "ChapterFacade.generated.h"

/**
 * Chapter Facade（ADR-0012 §8）— 章节生命周期对外入口。
 *
 * 职责：
 *   - 持有并暴露 FDaMouChapterStateMachine（ADR-0011 §DaMouWorld）
 *   - typed BlueprintCallable API：BeginChapter / MarkActive / CompleteChapter / ReturnToIdle
 *   - 查询 IsActive / IsLoading / IsCompleted / IsRunning
 *
 * 调用方约定（ADR-0012）：
 *   - UI 在主菜单"开始章节"按钮调 BeginChapter
 *   - 章节加载完成（资产准备好）调 MarkActive
 *   - 章节结束（剧情结束 / boss 死亡）调 CompleteChapter
 *   - Outro 完成回主菜单调 ReturnToIdle
 *   - 上层监听 OnChapterStateChanged 做 SaveFacade 钩子、UI 切换、卸载等副作用
 *
 * 不持有章节具体内容（关卡数据归 UWorld / DataAsset），只管"生命周期阶段"。
 *
 * 模块归属：DaMouWorld（持 ChapterStateMachine 必须依赖该模块）。
 */
UCLASS(BlueprintType)
class DAMOUWORLD_API UChapterFacade : public UDaMouFacadeBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual FName GetFacadeName() const override { return TEXT("Chapter"); }

	//~ Typed lifecycle API
	UFUNCTION(BlueprintCallable, Category = "DaMou|Chapter")
	bool BeginChapter();

	UFUNCTION(BlueprintCallable, Category = "DaMou|Chapter")
	bool MarkActive();

	UFUNCTION(BlueprintCallable, Category = "DaMou|Chapter")
	bool CompleteChapter();

	UFUNCTION(BlueprintCallable, Category = "DaMou|Chapter")
	bool ReturnToIdle();

	//~ Queries
	UFUNCTION(BlueprintPure, Category = "DaMou|Chapter")
	bool IsActive() const;

	UFUNCTION(BlueprintPure, Category = "DaMou|Chapter")
	bool IsLoading() const;

	UFUNCTION(BlueprintPure, Category = "DaMou|Chapter")
	bool IsCompleted() const;

	UFUNCTION(BlueprintPure, Category = "DaMou|Chapter")
	bool IsRunning() const;

	/** 调试：返回当前状态名 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Chapter")
	FString GetCurrentStateName() const;

	/** C++ 侧访问内部状态机（不暴露给蓝图，避免越层调用） */
	FDaMouChapterStateMachine& GetChapterSM() { return ChapterSM; }

private:
	FDaMouChapterStateMachine ChapterSM;
};
