// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/StateMachine/StateContext.h"

/**
 * 状态节点契约（ADR-0013）。
 *
 * 每个节点必须能报出自己的 StateId。OnEnter/OnExit/OnTick 默认空实现。
 * 业务侧通过派生这个接口实现一个具体节点。
 */
class DAMOUCORE_API IDaMouStateNode
{
public:
	virtual ~IDaMouStateNode() = default;

	virtual FName GetStateId() const = 0;

	virtual void OnEnter(FDaMouStateContext& Ctx) {}
	virtual void OnExit(FDaMouStateContext& Ctx) {}
	virtual void OnTick(FDaMouStateContext& Ctx, float DeltaTime) {}
};
