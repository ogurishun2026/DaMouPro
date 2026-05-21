// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/StateMachine/ChapterStateMachine.h"
#include "Core/StateMachine/IStateNode.h"
#include "Foundation/DaMouLog.h"

namespace DaMouChapter
{
	static const FName Id_Idle      = TEXT("Chapter.Idle");
	static const FName Id_Loading   = TEXT("Chapter.Loading");
	static const FName Id_Active    = TEXT("Chapter.Active");
	static const FName Id_Completed = TEXT("Chapter.Completed");

	FName ToStateId(EDaMouChapterState State)
	{
		switch (State)
		{
		case EDaMouChapterState::Idle:      return Id_Idle;
		case EDaMouChapterState::Loading:   return Id_Loading;
		case EDaMouChapterState::Active:    return Id_Active;
		case EDaMouChapterState::Completed: return Id_Completed;
		}
		return NAME_None;
	}

	EDaMouChapterState FromStateId(FName Id)
	{
		if (Id == Id_Idle)      return EDaMouChapterState::Idle;
		if (Id == Id_Loading)   return EDaMouChapterState::Loading;
		if (Id == Id_Active)    return EDaMouChapterState::Active;
		if (Id == Id_Completed) return EDaMouChapterState::Completed;
		return EDaMouChapterState::Idle;
	}

	FString StateName(EDaMouChapterState State)
	{
		return ToStateId(State).ToString();
	}
}

namespace
{
	struct FChapterNode : public IDaMouStateNode
	{
		FName Id;
		explicit FChapterNode(FName InId) : Id(InId) {}
		virtual FName GetStateId() const override { return Id; }
		virtual void OnEnter(FDaMouStateContext& Ctx) override
		{
			UE_LOG(LogDaMouState, Log, TEXT("Chapter enter: %s"), *Id.ToString());
		}
		virtual void OnExit(FDaMouStateContext& Ctx) override
		{
			UE_LOG(LogDaMouState, Log, TEXT("Chapter exit:  %s"), *Id.ToString());
		}
	};
}

FDaMouChapterStateMachine::FDaMouChapterStateMachine()
{
	RegisterAllStates();
	RegisterAllTransitions();
}

FDaMouChapterStateMachine::~FDaMouChapterStateMachine() = default;

void FDaMouChapterStateMachine::RegisterAllStates()
{
	using namespace DaMouChapter;
	Core.RegisterState(MakeShared<FChapterNode>(Id_Idle));
	Core.RegisterState(MakeShared<FChapterNode>(Id_Loading));
	Core.RegisterState(MakeShared<FChapterNode>(Id_Active));
	Core.RegisterState(MakeShared<FChapterNode>(Id_Completed));
}

void FDaMouChapterStateMachine::RegisterAllTransitions()
{
	using namespace DaMouChapter;
	const TArray<TPair<FName, FName>> Edges = {
		{Id_Idle,      Id_Loading},
		{Id_Loading,   Id_Active},
		{Id_Loading,   Id_Idle},     // 加载取消
		{Id_Active,    Id_Completed},
		{Id_Active,    Id_Idle},     // 章节中断
		{Id_Completed, Id_Idle},
	};
	for (const TPair<FName, FName>& Edge : Edges)
	{
		Core.RegisterTransition({Edge.Key, Edge.Value, nullptr});
	}
}

void FDaMouChapterStateMachine::Start(UObject* Owner)
{
	FDaMouStateContext Ctx;
	Ctx.Owner = Owner;
	Core.Start(DaMouChapter::Id_Idle, MoveTemp(Ctx));
}

void FDaMouChapterStateMachine::Stop()
{
	Core.Stop();
}

bool FDaMouChapterStateMachine::RequestTransition(EDaMouChapterState NewState)
{
	return Core.RequestTransition(DaMouChapter::ToStateId(NewState));
}

EDaMouChapterState FDaMouChapterStateMachine::GetCurrentState() const
{
	return DaMouChapter::FromStateId(Core.GetCurrentState());
}

EDaMouChapterState FDaMouChapterStateMachine::GetPreviousState() const
{
	return DaMouChapter::FromStateId(Core.GetPreviousState());
}
