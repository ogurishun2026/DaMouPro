// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/StateMachine/GameFlowStateMachine.h"
#include "Core/StateMachine/IStateNode.h"
#include "Foundation/DaMouLog.h"

namespace DaMouGameFlow
{
	static const FName Id_Boot      = TEXT("GameFlow.Boot");
	static const FName Id_Loading   = TEXT("GameFlow.Loading");
	static const FName Id_MainMenu  = TEXT("GameFlow.MainMenu");
	static const FName Id_InChapter = TEXT("GameFlow.InChapter");
	static const FName Id_Paused    = TEXT("GameFlow.Paused");
	static const FName Id_Quitting  = TEXT("GameFlow.Quitting");

	FName ToStateId(EDaMouGameFlowState State)
	{
		switch (State)
		{
		case EDaMouGameFlowState::Boot:      return Id_Boot;
		case EDaMouGameFlowState::Loading:   return Id_Loading;
		case EDaMouGameFlowState::MainMenu:  return Id_MainMenu;
		case EDaMouGameFlowState::InChapter: return Id_InChapter;
		case EDaMouGameFlowState::Paused:    return Id_Paused;
		case EDaMouGameFlowState::Quitting:  return Id_Quitting;
		}
		return NAME_None;
	}

	EDaMouGameFlowState FromStateId(FName Id)
	{
		if (Id == Id_Boot)      return EDaMouGameFlowState::Boot;
		if (Id == Id_Loading)   return EDaMouGameFlowState::Loading;
		if (Id == Id_MainMenu)  return EDaMouGameFlowState::MainMenu;
		if (Id == Id_InChapter) return EDaMouGameFlowState::InChapter;
		if (Id == Id_Paused)    return EDaMouGameFlowState::Paused;
		if (Id == Id_Quitting)  return EDaMouGameFlowState::Quitting;
		return EDaMouGameFlowState::Boot;
	}

	FString StateName(EDaMouGameFlowState State)
	{
		return ToStateId(State).ToString();
	}
}

//-----------------------------------------------------------------------------
// 简单节点：每个 GameFlow 状态对应一个无副作用的命名节点。
// 上层通过 OnStateChanged 监听做副作用，节点本身不耦合具体业务。
//-----------------------------------------------------------------------------
namespace
{
	struct FGameFlowNode : public IDaMouStateNode
	{
		FName Id;
		explicit FGameFlowNode(FName InId) : Id(InId) {}
		virtual FName GetStateId() const override { return Id; }
		virtual void OnEnter(FDaMouStateContext& Ctx) override
		{
			UE_LOG(LogDaMouState, Log, TEXT("GameFlow enter: %s"), *Id.ToString());
		}
		virtual void OnExit(FDaMouStateContext& Ctx) override
		{
			UE_LOG(LogDaMouState, Log, TEXT("GameFlow exit:  %s"), *Id.ToString());
		}
	};
}

//-----------------------------------------------------------------------------
// FDaMouGameFlowStateMachine
//-----------------------------------------------------------------------------

FDaMouGameFlowStateMachine::FDaMouGameFlowStateMachine()
{
	RegisterAllStates();
	RegisterAllTransitions();
}

FDaMouGameFlowStateMachine::~FDaMouGameFlowStateMachine() = default;

void FDaMouGameFlowStateMachine::RegisterAllStates()
{
	using namespace DaMouGameFlow;
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_Boot));
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_Loading));
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_MainMenu));
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_InChapter));
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_Paused));
	Core.RegisterState(MakeShared<FGameFlowNode>(Id_Quitting));
}

void FDaMouGameFlowStateMachine::RegisterAllTransitions()
{
	using namespace DaMouGameFlow;
	const TArray<TPair<FName, FName>> Edges = {
		{Id_Boot,      Id_Loading},
		{Id_Boot,      Id_Quitting},
		{Id_Loading,   Id_MainMenu},
		{Id_Loading,   Id_InChapter},
		{Id_MainMenu,  Id_Loading},
		{Id_MainMenu,  Id_Quitting},
		{Id_InChapter, Id_Paused},
		{Id_InChapter, Id_Loading},
		{Id_InChapter, Id_Quitting},
		{Id_Paused,    Id_InChapter},
		{Id_Paused,    Id_Loading},
	};
	for (const TPair<FName, FName>& Edge : Edges)
	{
		Core.RegisterTransition({Edge.Key, Edge.Value, nullptr});
	}
}

void FDaMouGameFlowStateMachine::Start(UObject* Owner)
{
	FDaMouStateContext Ctx;
	Ctx.Owner = Owner;
	Core.Start(DaMouGameFlow::Id_Boot, MoveTemp(Ctx));
}

void FDaMouGameFlowStateMachine::Stop()
{
	Core.Stop();
}

bool FDaMouGameFlowStateMachine::RequestTransition(EDaMouGameFlowState NewState)
{
	return Core.RequestTransition(DaMouGameFlow::ToStateId(NewState));
}

EDaMouGameFlowState FDaMouGameFlowStateMachine::GetCurrentState() const
{
	return DaMouGameFlow::FromStateId(Core.GetCurrentState());
}

EDaMouGameFlowState FDaMouGameFlowStateMachine::GetPreviousState() const
{
	return DaMouGameFlow::FromStateId(Core.GetPreviousState());
}

bool FDaMouGameFlowStateMachine::IsInChapterFlow() const
{
	const EDaMouGameFlowState S = GetCurrentState();
	return S == EDaMouGameFlowState::InChapter || S == EDaMouGameFlowState::Paused;
}
