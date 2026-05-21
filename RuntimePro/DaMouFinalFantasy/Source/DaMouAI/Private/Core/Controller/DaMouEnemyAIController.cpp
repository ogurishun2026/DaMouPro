// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Controller/DaMouEnemyAIController.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Foundation/DaMouLog.h"

ADaMouEnemyAIController::ADaMouEnemyAIController()
{
	// 默认设为"敌人"team；具体队伍编号由派生类/BP 配置覆盖
}

void ADaMouEnemyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (ADaMouCharacterBase* Char = Cast<ADaMouCharacterBase>(InPawn))
	{
		UE_LOG(LogDaMouAI, Verbose, TEXT("EnemyAIController possessed %s"), *Char->GetName());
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
	Super::OnUnPossess();
}

ADaMouCharacterBase* ADaMouEnemyAIController::GetControlledCharacter() const
{
	return Cast<ADaMouCharacterBase>(GetPawn());
}
