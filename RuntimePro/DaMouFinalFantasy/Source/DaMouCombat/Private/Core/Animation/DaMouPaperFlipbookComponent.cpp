// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Animation/DaMouPaperFlipbookComponent.h"
#include "PaperFlipbookComponent.h"

UDaMouPaperFlipbookComponent::UDaMouPaperFlipbookComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDaMouPaperFlipbookComponent::InitializeComponent()
{
	Super::InitializeComponent();

	// 创建内部 PaperFlipbookComponent
	FlipbookComponent = NewObject<UPaperFlipbookComponent>(this, TEXT("FlipbookComponent"));
	FlipbookComponent->SetupAttachment(GetOwner()->GetRootComponent());
	FlipbookComponent->RegisterComponent();
	FlipbookComponent->SetLooping(true);
	FlipbookComponent->SetPlaybackPosition(0.f);
}

void UDaMouPaperFlipbookComponent::BeginPlay()
{
	Super::BeginPlay();

	// 初始化默认动画
	if (FlipbookMap.Num() > 0)
	{
		SetAnimState(EDaMouAnimState::NormalIdle, true);
	}
	else
	{
		UE_LOG(LogDaMouCombat, Warning, TEXT("[Flipbook] %s 没有配置 FlipbookMap，请检查 CSV 或蓝图配置"), *GetOwner()->GetName());
	}
}

void UDaMouPaperFlipbookComponent::SetAnimState(EDaMouAnimState NewState, bool bForceRestart)
{
	if (!bForceRestart && CurrentState == NewState && FlipbookComponent->IsPlaying())
	{
		return;
	}

	EDaMouAnimState OldState = CurrentState;
	CurrentState = NewState;

	PlayFlipbookForState(NewState, bForceRestart);

	OnAnimStateChanged.Broadcast(static_cast<float>(OldState), static_cast<float>(NewState));
}

void UDaMouPaperFlipbookComponent::SetInCombat(bool bNewInCombat)
{
	if (bInCombat == bNewInCombat)
	{
		return;
	}

	bInCombat = bNewInCombat;

	// 切换 idle 动画
	if (CurrentState == EDaMouAnimState::NormalIdle || CurrentState == EDaMouAnimState::CombatIdle)
	{
		SetAnimState(bInCombat ? EDaMouAnimState::CombatIdle : EDaMouAnimState::NormalIdle, true);
	}
}

void UDaMouPaperFlipbookComponent::PlayFlipbookForState(EDaMouAnimState State, bool bForceRestart)
{
	// 在 FlipbookMap 中查找对应状态的 Flipbook
	for (const FDmFlipbookEntry& Entry : FlipbookMap)
	{
		if (Entry.State == State && Entry.Flipbook)
		{
			FlipbookComponent->SetFlipbook(Entry.Flipbook);
			FlipbookComponent->SetLooping(State == EDaMouAnimState::NormalIdle || State == EDaMouAnimState::CombatIdle);
			FlipbookComponent->SetPlaybackPosition(0.f);
			FlipbookComponent->Play();
			UE_LOG(LogDaMouCombat, Verbose, TEXT("[Flipbook] 播放动画状态 %d，Flipbook: %s"),
				static_cast<int32>(State), *Entry.Flipbook->GetName());
			return;
		}
	}

	UE_LOG(LogDaMouCombat, Warning, TEXT("[Flipbook] 状态 %d 没有配置 Flipbook"), static_cast<int32>(State));
}
