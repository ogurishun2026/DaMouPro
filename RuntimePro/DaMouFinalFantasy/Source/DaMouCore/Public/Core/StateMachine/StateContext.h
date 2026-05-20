// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtr.h"

/**
 * 状态机上下文（ADR-0013）。
 *
 * 业务侧可附 Owner（弱引用，避免循环）和 UserData（业务侧自定 struct 指针）。
 * 状态节点的 OnEnter/Exit/Tick 都能拿到这个 context。
 */
struct DAMOUCORE_API FDaMouStateContext
{
	TWeakObjectPtr<UObject> Owner;
	void* UserData = nullptr;
};
