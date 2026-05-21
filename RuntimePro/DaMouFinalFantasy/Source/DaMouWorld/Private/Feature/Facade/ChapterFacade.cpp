// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/ChapterFacade.h"
#include "Foundation/DaMouLog.h"

void UChapterFacade::Initialize()
{
	UE_LOG(LogDaMou, Verbose, TEXT("UChapterFacade::Initialize"));
	// Start 进入 Idle；Owner 用 this（Facade 自己），FDaMouChapterStateMachine
	// 仅作弱引用记录，不持有 strong ref
	ChapterSM.Start(this);
}

void UChapterFacade::Shutdown()
{
	UE_LOG(LogDaMou, Verbose, TEXT("UChapterFacade::Shutdown"));
	ChapterSM.Stop();
}

bool UChapterFacade::BeginChapter()    { return ChapterSM.BeginLoading(); }
bool UChapterFacade::MarkActive()      { return ChapterSM.MarkActive(); }
bool UChapterFacade::CompleteChapter() { return ChapterSM.MarkCompleted(); }
bool UChapterFacade::ReturnToIdle()    { return ChapterSM.ReturnToIdle(); }

bool UChapterFacade::IsActive() const    { return ChapterSM.IsActive(); }
bool UChapterFacade::IsLoading() const   { return ChapterSM.IsLoading(); }
bool UChapterFacade::IsCompleted() const { return ChapterSM.IsCompleted(); }
bool UChapterFacade::IsRunning() const   { return ChapterSM.IsRunning(); }

FString UChapterFacade::GetCurrentStateName() const
{
	return DaMouChapter::StateName(ChapterSM.GetCurrentState());
}
