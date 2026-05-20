// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/GameAppFacade.h"
#include "Foundation/DaMouLog.h"

void UGameAppFacade::Initialize()
{
	UE_LOG(LogDaMouFacade, Log, TEXT("GameAppFacade::Initialize"));
	Flow.Start(this);
}

void UGameAppFacade::Shutdown()
{
	UE_LOG(LogDaMouFacade, Log, TEXT("GameAppFacade::Shutdown"));
	Flow.Stop();
}

bool UGameAppFacade::IsInChapter() const
{
	return Flow.IsInChapterFlow();
}

bool UGameAppFacade::IsPaused() const
{
	return Flow.GetCurrentState() == EDaMouGameFlowState::Paused;
}

bool UGameAppFacade::BeginLoading()  { return Flow.GoToLoading(); }
bool UGameAppFacade::GoToMainMenu()  { return Flow.GoToMainMenu(); }
bool UGameAppFacade::EnterChapter()  { return Flow.EnterChapter(); }
bool UGameAppFacade::Pause()         { return Flow.Pause(); }
bool UGameAppFacade::Resume()        { return Flow.Resume(); }
bool UGameAppFacade::Quit()          { return Flow.Quit(); }

FString UGameAppFacade::GetCurrentFlowStateName() const
{
	return DaMouGameFlow::StateName(Flow.GetCurrentState());
}
