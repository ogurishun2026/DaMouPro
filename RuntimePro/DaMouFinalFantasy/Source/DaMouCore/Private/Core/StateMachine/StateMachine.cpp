// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/StateMachine/StateMachine.h"
#include "Foundation/DaMouLog.h"

FDaMouStateMachine::~FDaMouStateMachine()
{
	if (bRunning)
	{
		Stop();
	}
}

void FDaMouStateMachine::RegisterState(TSharedRef<IDaMouStateNode> Node)
{
	const FName Id = Node->GetStateId();
	States.Add(Id, Node);
}

void FDaMouStateMachine::RegisterTransition(const FDaMouStateTransitionRule& Rule)
{
	Transitions.Add(Rule);
}

IDaMouStateNode* FDaMouStateMachine::FindNode(FName Id) const
{
	const TSharedRef<IDaMouStateNode>* Found = States.Find(Id);
	return Found ? &Found->Get() : nullptr;
}

const FDaMouStateTransitionRule* FDaMouStateMachine::FindRule(FName From, FName To) const
{
	for (const FDaMouStateTransitionRule& Rule : Transitions)
	{
		if (Rule.FromState == From && Rule.ToState == To)
		{
			return &Rule;
		}
	}
	return nullptr;
}

void FDaMouStateMachine::Start(FName InitialState, FDaMouStateContext InContext)
{
	if (bRunning)
	{
		UE_LOG(LogDaMouState, Warning, TEXT("Start() called while already running, ignoring"));
		return;
	}

	Context = MoveTemp(InContext);
	IDaMouStateNode* Node = FindNode(InitialState);
	if (!Node)
	{
		UE_LOG(LogDaMouState, Error, TEXT("Start: initial state %s not registered"), *InitialState.ToString());
		return;
	}

	CurrentState = InitialState;
	PreviousState = InitialState;
	bRunning = true;
	Node->OnEnter(Context);

	UE_LOG(LogDaMouState, Log, TEXT("StateMachine started in %s"), *InitialState.ToString());
}

void FDaMouStateMachine::Tick(float DeltaTime)
{
	if (!bRunning)
	{
		return;
	}
	if (IDaMouStateNode* Node = FindNode(CurrentState))
	{
		Node->OnTick(Context, DeltaTime);
	}
}

void FDaMouStateMachine::Stop()
{
	if (!bRunning)
	{
		return;
	}
	if (IDaMouStateNode* Node = FindNode(CurrentState))
	{
		Node->OnExit(Context);
	}
	bRunning = false;
	UE_LOG(LogDaMouState, Log, TEXT("StateMachine stopped (was in %s)"), *CurrentState.ToString());
}

bool FDaMouStateMachine::RequestTransition(FName ToState)
{
	if (!bRunning)
	{
		return false;
	}
	if (ToState == CurrentState)
	{
		return false;
	}
	IDaMouStateNode* NewNode = FindNode(ToState);
	if (!NewNode)
	{
		UE_LOG(LogDaMouState, Warning, TEXT("RequestTransition: target state %s not registered"), *ToState.ToString());
		return false;
	}
	const FDaMouStateTransitionRule* Rule = FindRule(CurrentState, ToState);
	if (!Rule)
	{
		UE_LOG(LogDaMouState, Verbose, TEXT("RequestTransition: no rule %s -> %s"),
			*CurrentState.ToString(), *ToState.ToString());
		return false;
	}
	if (Rule->Predicate && !Rule->Predicate(Context))
	{
		UE_LOG(LogDaMouState, Verbose, TEXT("RequestTransition: predicate rejected %s -> %s"),
			*CurrentState.ToString(), *ToState.ToString());
		return false;
	}

	if (IDaMouStateNode* OldNode = FindNode(CurrentState))
	{
		OldNode->OnExit(Context);
	}

	const FName OldState = CurrentState;
	PreviousState = OldState;
	CurrentState = ToState;
	NewNode->OnEnter(Context);

	UE_LOG(LogDaMouState, Log, TEXT("StateMachine transition: %s -> %s"),
		*OldState.ToString(), *ToState.ToString());

	OnStateChanged.Broadcast(OldState, ToState);
	return true;
}

FString FDaMouStateMachine::ToDebugString() const
{
	return FString::Printf(TEXT("[StateMachine running=%d current=%s previous=%s states=%d transitions=%d]"),
		bRunning ? 1 : 0,
		*CurrentState.ToString(),
		*PreviousState.ToString(),
		States.Num(),
		Transitions.Num());
}
