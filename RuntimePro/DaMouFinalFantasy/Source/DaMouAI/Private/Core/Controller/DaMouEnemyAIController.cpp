// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Controller/DaMouEnemyAIController.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Core/Combat/AI/DaMouCurrentTargetComponent.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ADaMouEnemyAIController::ADaMouEnemyAIController()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;  // 5 Hz 决策频率，足够近战 AI
}

void ADaMouEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ADaMouCharacterBase* Char = Cast<ADaMouCharacterBase>(InPawn))
	{
		UE_LOG(LogDaMouAI, Verbose, TEXT("EnemyAIController possessed %s"), *Char->GetName());

		// Pawn 上确保有 CurrentTargetComponent（蓝图也可以预先在 BP 加，这里兜底）
		UDaMouCurrentTargetComponent* TargetComp = Char->FindComponentByClass<UDaMouCurrentTargetComponent>();
		if (!TargetComp)
		{
			TargetComp = NewObject<UDaMouCurrentTargetComponent>(Char, TEXT("CurrentTarget"));
			TargetComp->RegisterComponent();
		}
		CachedTargetComp = TargetComp;

		OnControlledCharacterPossessed(Char);
	}
	else
	{
		UE_LOG(LogDaMouAI, Verbose,
			TEXT("EnemyAIController possessed non-DaMou pawn %s — skip Character init"),
			*GetNameSafe(InPawn));
	}
}

void ADaMouEnemyAIController::OnUnPossess()
{
	UE_LOG(LogDaMouAI, Verbose, TEXT("EnemyAIController unpossessed"));
	if (UDaMouCurrentTargetComponent* TargetComp = CachedTargetComp.Get())
	{
		TargetComp->SetCurrentTarget(nullptr);
	}
	CachedTargetComp.Reset();
	LastSeenTarget.Reset();
	Super::OnUnPossess();
}

ADaMouCharacterBase* ADaMouEnemyAIController::GetControlledCharacter() const
{
	return Cast<ADaMouCharacterBase>(GetPawn());
}

bool ADaMouEnemyAIController::HasTarget() const
{
	return LastSeenTarget.IsValid();
}

void ADaMouEnemyAIController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	DebugTickDecision(DeltaSeconds);
}

bool ADaMouEnemyAIController::DebugTickDecision(float /*DeltaSeconds*/)
{
	APawn* SelfPawn = GetPawn();
	if (!SelfPawn) { return false; }

	UWorld* World = GetWorld();
	if (!World) { return false; }

	// 死了就不决策（避免广播完 OnDied 后 AI 还在嘎嘎攻击）
	ADaMouCharacterBase* SelfChar = Cast<ADaMouCharacterBase>(SelfPawn);
	if (SelfChar && SelfChar->IsDead()) { return false; }

	// 1) 感知：World 第一个 PlayerController 的 Pawn 在半径内吗？
	//    （单机阶段足够；多 PC / 团战留给 ADR-005x）
	APawn* PlayerPawn = nullptr;
	if (APlayerController* PC = World->GetFirstPlayerController())
	{
		PlayerPawn = PC->GetPawn();
	}

	bool bSeesTarget = false;
	if (PlayerPawn && PlayerPawn != SelfPawn)
	{
		const float DistSq = FVector::DistSquared(SelfPawn->GetActorLocation(), PlayerPawn->GetActorLocation());
		const float RadSq  = PerceptionRadius * PerceptionRadius;
		if (DistSq <= RadSq)
		{
			// 玩家死了就不算可感知目标
			ADaMouCharacterBase* PlayerChar = Cast<ADaMouCharacterBase>(PlayerPawn);
			bSeesTarget = !(PlayerChar && PlayerChar->IsDead());
		}
	}

	// 2) 写入：SetCurrentTarget(看到的玩家 / nullptr)
	if (UDaMouCurrentTargetComponent* TargetComp = CachedTargetComp.Get())
	{
		TargetComp->SetCurrentTarget(bSeesTarget ? PlayerPawn : nullptr);
	}
	LastSeenTarget = bSeesTarget ? TWeakObjectPtr<AActor>(PlayerPawn) : nullptr;

	// 3) 决策：看到目标 + cooldown 走完 → TryActivate
	if (!bSeesTarget) { return false; }
	if (!EnemyAttackAbility) { return false; }

	const float Now = World->GetTimeSeconds();
	if (Now - LastAttackTime < AttackCooldownSec) { return false; }

	UAbilitySystemComponent* SelfASC = SelfChar ? SelfChar->GetAbilitySystemComponent() : nullptr;
	if (!SelfASC) { return false; }

	// AI 触发：不传 EventData，目标解析由 EnemyAttack Ability 走 CurrentTargetComponent
	const bool bActivated = SelfASC->TryActivateAbilityByClass(EnemyAttackAbility);
	if (bActivated)
	{
		LastAttackTime = Now;
		UE_LOG(LogDaMouAI, Verbose, TEXT("%s: AI fired EnemyAttack at %s"),
			*SelfPawn->GetName(), *PlayerPawn->GetName());
	}
	return bActivated;
}
