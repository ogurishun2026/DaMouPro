// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "Core/Controller/DaMouEnemyAIController.h"
#include "EnemyAIControllerTest.generated.h"

/**
 * 测试-only AIController 派生：重写 OnControlledCharacterPossessed
 * 让单测能验证 virtual hook 被正确调用（audit I-5）。
 */
UCLASS()
class UDaMouTestAICtrlSpy : public UObject
{
	GENERATED_BODY()
};

UCLASS()
class ADaMouTestEnemyAIController : public ADaMouEnemyAIController
{
	GENERATED_BODY()

public:
	int32 PossessHookCount = 0;
	TWeakObjectPtr<ADaMouCharacterBase> LastPossessedCharacter;

protected:
	virtual void OnControlledCharacterPossessed(ADaMouCharacterBase* InCharacter) override
	{
		++PossessHookCount;
		LastPossessedCharacter = InCharacter;
	}
};
