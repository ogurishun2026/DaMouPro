// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "DaMouFacadeBase.generated.h"

/**
 * Facade 抽象基类（ADR-0012）。
 *
 * Facade 是项目应用层入口，所有跨模块协作必须通过 Facade。
 * 派生 Facade 是 UObject，由 UDaMouGameInstance 在 Init() 阶段 NewObject 并持有
 * UPROPERTY() 引用，生命周期与 GameInstance 一致。
 *
 * 子类约定：
 *   - 覆盖 Initialize/Shutdown 完成内部状态准备和清理
 *   - 覆盖 GetFacadeName 返回稳定的英文名（用于日志/调试）
 *   - 公开 BlueprintCallable UFUNCTION 给蓝图调用
 *   - **不持有业务状态** — Facade 是无状态转发器；状态归 Subsystem / Component
 */
UCLASS(Abstract, BlueprintType)
class DAMOUCORE_API UDaMouFacadeBase : public UObject
{
	GENERATED_BODY()

public:
	/** GameInstance 在创建 Facade 后调用，做内部状态初始化 */
	virtual void Initialize() {}

	/** GameInstance 销毁时调用 */
	virtual void Shutdown() {}

	/** 子类必须覆盖：返回 Facade 标识名（用于日志/调试） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Facade")
	virtual FName GetFacadeName() const PURE_VIRTUAL(UDaMouFacadeBase::GetFacadeName, return NAME_None;);
};
