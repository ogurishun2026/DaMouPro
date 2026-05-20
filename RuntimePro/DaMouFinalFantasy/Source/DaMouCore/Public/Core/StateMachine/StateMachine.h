// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/StateMachine/StateContext.h"
#include "Core/StateMachine/IStateNode.h"
#include "Core/StateMachine/StateTransitionRule.h"
#include "Delegates/Delegate.h"

/**
 * 通用状态机内核（ADR-0013，纯 C++）。
 *
 * 用法：
 *   FDaMouStateMachine SM;
 *   SM.RegisterState(MakeShared<FExplorationNode>());
 *   SM.RegisterState(MakeShared<FCombatNode>());
 *   SM.RegisterTransition({TEXT("Exploration"), TEXT("Combat"), nullptr});
 *   SM.Start(TEXT("Exploration"), Ctx);
 *   ...
 *   SM.RequestTransition(TEXT("Combat"));   // 触发转换
 *   SM.Tick(DeltaTime);                      // 驱动当前节点 OnTick
 *   SM.Stop();
 *
 * 状态机非线程安全；预期在 game thread 调用。
 */
class DAMOUCORE_API FDaMouStateMachine
{
public:
	FDaMouStateMachine() = default;
	~FDaMouStateMachine();

	/** 注册一个状态节点；同名 StateId 已存在则覆盖 */
	void RegisterState(TSharedRef<IDaMouStateNode> Node);

	/** 注册一条转换规则 */
	void RegisterTransition(const FDaMouStateTransitionRule& Rule);

	/** 启动状态机：进入 InitialState 的 OnEnter，记录上下文 */
	void Start(FName InitialState, FDaMouStateContext InContext);

	/** 驱动当前节点 OnTick */
	void Tick(float DeltaTime);

	/** 停止：当前节点 OnExit；之后 IsRunning() == false */
	void Stop();

	/**
	 * 请求转换到 ToState。
	 *  - 状态机未启动：拒绝 (false)
	 *  - 同 state：拒绝 (false)，no-op
	 *  - 没有匹配的规则：拒绝
	 *  - Predicate 拒绝：拒绝
	 *  - 否则：执行 Old.OnExit → 切换 → New.OnEnter → broadcast → 返回 true
	 */
	bool RequestTransition(FName ToState);

	bool IsRunning() const { return bRunning; }
	FName GetCurrentState() const { return CurrentState; }
	FName GetPreviousState() const { return PreviousState; }

	/** 转换广播；参数：From, To */
	DECLARE_MULTICAST_DELEGATE_TwoParams(FOnStateChanged, FName /*From*/, FName /*To*/);
	FOnStateChanged OnStateChanged;

	/** 调试用：当前状态 + 历史一行字符串 */
	FString ToDebugString() const;

private:
	IDaMouStateNode* FindNode(FName Id) const;
	const FDaMouStateTransitionRule* FindRule(FName From, FName To) const;

private:
	TMap<FName, TSharedRef<IDaMouStateNode>> States;
	TArray<FDaMouStateTransitionRule> Transitions;
	FDaMouStateContext Context;
	FName CurrentState = NAME_None;
	FName PreviousState = NAME_None;
	bool bRunning = false;
};
