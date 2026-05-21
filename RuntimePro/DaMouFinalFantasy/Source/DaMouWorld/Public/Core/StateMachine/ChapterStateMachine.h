// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/StateMachine/StateMachine.h"

/**
 * 章节状态枚举（ADR-0013 模式 + ADR-0011 §DaMouWorld）。
 *
 * 与 GameFlow（应用级）正交：GameFlow.InChapter 进入后，由 ChapterStateMachine
 * 管理章节自身的生命周期（加载 / 激活 / 完成）。
 */
enum class EDaMouChapterState : uint8
{
	Idle,        // 未加载任何章节（GameFlow.MainMenu / 章节切换前）
	Loading,     // 异步加载中
	Active,      // 章节激活运行
	Completed,   // 章节完成（待 Outro / 存档 / 返回菜单），不是终态
};

namespace DaMouChapter
{
	DAMOUWORLD_API FName ToStateId(EDaMouChapterState State);
	DAMOUWORLD_API EDaMouChapterState FromStateId(FName Id);
	DAMOUWORLD_API FString StateName(EDaMouChapterState State);
}

/**
 * 章节生命周期状态机（ADR-0013 P1）。
 *
 * 合法转换（6 条）：
 *   Idle      → Loading              开始加载章节
 *   Loading   → Active                加载完成进入章节
 *   Loading   → Idle                  加载取消
 *   Active    → Completed             章节正常完成
 *   Active    → Idle                  章节中断（玩家退出 / 章节切换）
 *   Completed → Idle                  Outro 完成回到无章节
 *
 * 用法（典型由 GameFlow.InChapter 接管时实例化）：
 *   FDaMouChapterStateMachine SM;
 *   SM.Start(Owner);
 *   SM.RequestTransition(EDaMouChapterState::Loading);
 *   ...
 *   SM.RequestTransition(EDaMouChapterState::Active);
 *   ...
 *   SM.RequestTransition(EDaMouChapterState::Completed);
 *   SM.RequestTransition(EDaMouChapterState::Idle);
 *
 * 不耦合具体章节内容：节点本身无副作用，上层通过 OnStateChanged 监听做加载/卸载。
 */
class DAMOUWORLD_API FDaMouChapterStateMachine
{
public:
	FDaMouChapterStateMachine();
	~FDaMouChapterStateMachine();

	/** 启动：进入 Idle */
	void Start(UObject* Owner);

	/** 停止：当前节点 OnExit；之后 IsRunning()==false */
	void Stop();

	bool RequestTransition(EDaMouChapterState NewState);

	bool BeginLoading()   { return RequestTransition(EDaMouChapterState::Loading); }
	bool MarkActive()     { return RequestTransition(EDaMouChapterState::Active); }
	bool MarkCompleted()  { return RequestTransition(EDaMouChapterState::Completed); }
	bool ReturnToIdle()   { return RequestTransition(EDaMouChapterState::Idle); }

	EDaMouChapterState GetCurrentState() const;
	EDaMouChapterState GetPreviousState() const;
	bool IsRunning() const { return Core.IsRunning(); }

	bool IsActive() const     { return GetCurrentState() == EDaMouChapterState::Active; }
	bool IsLoading() const    { return GetCurrentState() == EDaMouChapterState::Loading; }
	bool IsCompleted() const  { return GetCurrentState() == EDaMouChapterState::Completed; }

	FDaMouStateMachine::FOnStateChanged& OnStateChanged() { return Core.OnStateChanged; }

private:
	void RegisterAllStates();
	void RegisterAllTransitions();

	FDaMouStateMachine Core;
};
