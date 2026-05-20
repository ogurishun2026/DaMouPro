// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/StateMachine/StateMachine.h"

/**
 * 项目级 GameFlow 状态枚举（ADR-0013）。
 *
 * 用 enum class 作为 typed API，内部映射到 FDaMouStateMachine 的 FName Id。
 * 状态语义见 architecture.md §12 + ADR-0013。
 */
enum class EDaMouGameFlowState : uint8
{
	Boot,       // 应用启动初始化
	Loading,    // 异步加载（菜单/章节过渡态）
	MainMenu,   // 主菜单
	InChapter,  // 章节进行中
	Paused,     // 章节内暂停
	Quitting,   // 正在退出（终态）
};

namespace DaMouGameFlow
{
	DAMOUCORE_API FName ToStateId(EDaMouGameFlowState State);
	DAMOUCORE_API EDaMouGameFlowState FromStateId(FName Id);
	DAMOUCORE_API FString StateName(EDaMouGameFlowState State);
}

/**
 * 应用级 GameFlow 状态机（ADR-0013 P0）。
 *
 * 在 FDaMouStateMachine 之上提供 typed API：
 *   GoToMainMenu / EnterChapter / Pause / Resume / Quit
 *
 * 所有路径走 RequestTransition；非法转换被规则拒绝，调用方拿到 false。
 *
 * 状态语义：
 *   Boot        — 应用启动初始化（FGameFlowStateMachine::Start 后的默认）
 *   Loading     — 异步加载（菜单/章节过渡态）
 *   MainMenu    — 主菜单
 *   InChapter   — 章节进行中
 *   Paused      — 章节内暂停
 *   Quitting    — 正在退出（终态，无 outgoing transition）
 *
 * 合法转换（11 条）：
 *   Boot      → Loading | Quitting
 *   Loading   → MainMenu | InChapter
 *   MainMenu  → Loading | Quitting
 *   InChapter → Paused | Loading | Quitting
 *   Paused    → InChapter | Loading
 */
class DAMOUCORE_API FDaMouGameFlowStateMachine
{
public:
	FDaMouGameFlowStateMachine();
	~FDaMouGameFlowStateMachine();

	/** 启动：进入 Boot；Owner 仅作弱引用记录 */
	void Start(UObject* Owner);

	/** 停止：当前节点 OnExit，状态机不再接受 transition */
	void Stop();

	/** 主动请求切换 */
	bool RequestTransition(EDaMouGameFlowState NewState);

	/** typed API（语义糖；调用 RequestTransition） */
	bool GoToLoading()        { return RequestTransition(EDaMouGameFlowState::Loading); }
	bool GoToMainMenu()       { return RequestTransition(EDaMouGameFlowState::MainMenu); }
	bool EnterChapter()       { return RequestTransition(EDaMouGameFlowState::InChapter); }
	bool Pause()              { return RequestTransition(EDaMouGameFlowState::Paused); }
	bool Resume()             { return RequestTransition(EDaMouGameFlowState::InChapter); }
	bool Quit()               { return RequestTransition(EDaMouGameFlowState::Quitting); }

	EDaMouGameFlowState GetCurrentState() const;
	EDaMouGameFlowState GetPreviousState() const;
	bool IsRunning() const { return Core.IsRunning(); }

	/** "InChapter 或 Paused" — 上层判断是否处于章节流程 */
	bool IsInChapterFlow() const;

	/** 监听状态变化 */
	FDaMouStateMachine::FOnStateChanged& OnStateChanged() { return Core.OnStateChanged; }

private:
	void RegisterAllStates();
	void RegisterAllTransitions();

	FDaMouStateMachine Core;
};
