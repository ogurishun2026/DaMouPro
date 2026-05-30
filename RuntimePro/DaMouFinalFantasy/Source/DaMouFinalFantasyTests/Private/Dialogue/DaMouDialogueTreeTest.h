// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Dialogue/DaMouDialogueManagerComponent.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"
#include "UObject/Object.h"
#include "DaMouDialogueTreeTest.generated.h"

/** 测试用监听器：记录对话事件 */
UCLASS()
class UDaMouDialogueTreeTestListener : public UObject
{
	GENERATED_BODY()

public:
	int32 NodeChangedCount = 0;
	int32 DialogueEndedCount = 0;
	FString LastNodeID;
	FText LastDisplayText;

	UFUNCTION()
	void HandleNodeChanged(const FDialogueNode& Node)
	{
		++NodeChangedCount;
		LastNodeID = Node.NodeID;
		LastDisplayText = Node.DisplayText;
	}

	UFUNCTION()
	void HandleDialogueEnded()
	{
		++DialogueEndedCount;
	}
};
