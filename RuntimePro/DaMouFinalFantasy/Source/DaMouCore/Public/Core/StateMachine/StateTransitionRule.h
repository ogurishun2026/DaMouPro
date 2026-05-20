// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/StateMachine/StateContext.h"

/**
 * 状态转换规则（ADR-0013）。
 *
 * 由 FromState → ToState 的有向连线，可附加 Predicate（无 predicate 时无条件通过）。
 * Predicate 是 TFunction，不进 UPROPERTY 序列化；状态机序列化只存当前 StateId。
 */
struct DAMOUCORE_API FDaMouStateTransitionRule
{
	FName FromState;
	FName ToState;

	/** 可选条件：返回 true 时允许转换。空 = 无条件 */
	TFunction<bool(const FDaMouStateContext&)> Predicate;
};
