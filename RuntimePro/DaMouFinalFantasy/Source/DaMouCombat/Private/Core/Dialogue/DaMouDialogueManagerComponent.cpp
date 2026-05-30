// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Dialogue/DaMouDialogueManagerComponent.h"
#include "Core/Dialogue/DaMouDialogueTypes.h"
#include "Foundation/DaMouLog.h"

UDaMouDialogueManagerComponent::UDaMouDialogueManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UDaMouDialogueManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	if (DialogueTable)
	{
		UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s initialized with table"), *GetOwner()->GetName());
	}
}

void UDaMouDialogueManagerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 仅在对话中且文本未完成时处理文本显示
	if (!bIsInDialogue || TextDisplayState.bIsComplete)
	{
		// 文本显示完成，检查自动前进
		if (bIsInDialogue && TextDisplayState.bIsComplete && AutoAdvanceDelay > 0.f)
		{
			const FDialogueNode* Current = GetCurrentNode();
			if (Current && Current->Choices.IsEmpty())
			{
				AutoAdvanceTimer += DeltaTime;
				if (AutoAdvanceTimer >= AutoAdvanceDelay)
				{
					AutoAdvanceTimer = 0.f;
					AdvanceToNext();
				}
			}
		}
		return;
	}

	// 文本逐字显示
	TextDisplayState.RemainingDelay -= DeltaTime;
	if (TextDisplayState.RemainingDelay <= 0.f)
	{
		int32 TextLength = TextDisplayState.FullText.Len();
		if (TextDisplayState.DisplayedCharCount < TextLength)
		{
			// 显示下一字符
			TextDisplayState.DisplayedCharCount++;
			TextDisplayState.RemainingDelay = CharDisplayDelay;

			// 更新可见文本（Story-002：逐字显示）
			FString VisibleStr = TextDisplayState.FullText.ToString().Left(TextDisplayState.DisplayedCharCount);
			FText VisibleText = FText::FromString(VisibleStr);
			OnVisibleTextChanged.Broadcast(VisibleText);
		}
		else
		{
			// 文本显示完成
			TextDisplayState.bIsComplete = true;
			TextDisplayState.RemainingDelay = 0.f;
			OnTextDisplayComplete.Broadcast();
			UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s Text display complete"), *GetOwner()->GetName());
		}
	}
}

void UDaMouDialogueManagerComponent::SetDialogueTable(UDataTable* InTable)
{
	DialogueTable = InTable;
	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s SetDialogueTable"), *GetOwner()->GetName());
}

void UDaMouDialogueManagerComponent::StartDialogue(const FString& StartNodeID)
{
	if (!DialogueTable)
	{
		UE_LOG(LogDaMouDialogue, Error, TEXT("[Dialogue] %s StartDialogue: DialogueTable is null"), *GetOwner()->GetName());
		return;
	}

	FDialogueNode* StartNode = DialogueTable->FindRow<FDialogueNode>(FName(StartNodeID), nullptr);
	if (!StartNode)
	{
		UE_LOG(LogDaMouDialogue, Error, TEXT("[Dialogue] %s StartDialogue: Node '%s' not found"), *GetOwner()->GetName(), *StartNodeID);
		return;
	}

	CurrentNodeID = StartNodeID;
	bIsInDialogue = true;
	AutoAdvanceTimer = 0.f;

	// 从起始节点获取NPC ID（如果SpeakerID不是Player）
	// 如果需要特定NPC对话，调用 SetCurrentNPCID 设置
	if (StartNode->SpeakerID != TEXT("Player"))
	{
		CurrentNPCID = StartNode->SpeakerID;
	}

	// 初始化文本显示状态（Story-002）
	TextDisplayState.FullText = StartNode->DisplayText;
	TextDisplayState.DisplayedCharCount = 0;
	TextDisplayState.RemainingDelay = BaseDisplayDelay;
	TextDisplayState.bIsComplete = false;

	UE_LOG(LogDaMouDialogue, Log, TEXT("[Dialogue] %s StartDialogue: NodeID='%s', TextLength=%d"),
		*GetOwner()->GetName(), *StartNodeID, StartNode->DisplayText.Len());

	OnDialogueNodeChanged.Broadcast(*StartNode);
}

const FDialogueNode* UDaMouDialogueManagerComponent::FindNode(const FString& NodeID) const
{
	if (!DialogueTable)
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] FindNode: DialogueTable is null"));
		return nullptr;
	}

	if (NodeID.IsEmpty())
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] FindNode: NodeID is empty"));
		return nullptr;
	}

	FDialogueNode* Node = DialogueTable->FindRow<FDialogueNode>(FName(NodeID), nullptr);
	if (!Node)
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] FindNode: Node '%s' not found"), *NodeID);
		return nullptr;
	}

	return Node;
}

const FDialogueNode* UDaMouDialogueManagerComponent::GetCurrentNode() const
{
	return FindNode(CurrentNodeID);
}

void UDaMouDialogueManagerComponent::AdvanceToNext()
{
	if (!bIsInDialogue)
	{
		return;
	}

	const FDialogueNode* Current = GetCurrentNode();
	if (!Current)
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] %s AdvanceToNext: Current node is null"), *GetOwner()->GetName());
		EndDialogue();
		return;
	}

	// 如果有选项，不自动前进，等待玩家选择
	if (Current->Choices.Num() > 0)
	{
		UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s AdvanceToNext: Node has choices, waiting for SelectChoice"), *GetOwner()->GetName());
		return;
	}

	// 如果没有下一节点，结束对话
	if (Current->NextNodeID.IsEmpty())
	{
		UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s AdvanceToNext: No next node, ending dialogue"), *GetOwner()->GetName());
		EndDialogue();
		return;
	}

	// 前进到下一节点
	const FDialogueNode* Next = FindNode(Current->NextNodeID);
	if (!Next)
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] %s AdvanceToNext: Next node '%s' not found, ending dialogue"),
			*GetOwner()->GetName(), *Current->NextNodeID);
		EndDialogue();
		return;
	}

	CurrentNodeID = Current->NextNodeID;
	AutoAdvanceTimer = 0.f;

	// 重置文本显示状态（Story-002）
	TextDisplayState.FullText = Next->DisplayText;
	TextDisplayState.DisplayedCharCount = 0;
	TextDisplayState.RemainingDelay = BaseDisplayDelay;
	TextDisplayState.bIsComplete = false;

	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s AdvanceToNext: NodeID='%s'"), *GetOwner()->GetName(), *CurrentNodeID);

	OnDialogueNodeChanged.Broadcast(*Next);
}

void UDaMouDialogueManagerComponent::SelectChoice(int32 ChoiceIndex)
{
	// SelectChoice 委托给 MakeChoice 处理（包含条件检查和效果执行）
	MakeChoice(ChoiceIndex);
}

void UDaMouDialogueManagerComponent::EndDialogue()
{
	if (!bIsInDialogue)
	{
		return;
	}

	// 增加NPC对话次数（Story-004）
	if (!CurrentNPCID.IsEmpty())
	{
		if (int32* Count = DialogueCountMap.Find(CurrentNPCID))
		{
			*Count = *Count + 1;
		}
		else
		{
			DialogueCountMap.Add(CurrentNPCID, 1);
		}
		UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s EndDialogue, NPC='%s', Count=%d"),
			*GetOwner()->GetName(), *CurrentNPCID, GetDialogueCount(CurrentNPCID));
	}

	bIsInDialogue = false;
	CurrentNodeID = TEXT("");
	AutoAdvanceTimer = 0.f;

	// 重置文本显示状态
	TextDisplayState = FDmTextDisplayState();

	UE_LOG(LogDaMouDialogue, Log, TEXT("[Dialogue] %s EndDialogue"), *GetOwner()->GetName());

	OnDialogueEnded.Broadcast();
}

void UDaMouDialogueManagerComponent::SkipText()
{
	if (!bIsInDialogue || TextDisplayState.bIsComplete)
	{
		return;
	}

	// 直接显示全部文本
	TextDisplayState.DisplayedCharCount = TextDisplayState.FullText.Len();
	TextDisplayState.bIsComplete = true;
	TextDisplayState.RemainingDelay = 0.f;

	FText VisibleText = TextDisplayState.FullText;
	OnVisibleTextChanged.Broadcast(VisibleText);
	OnTextDisplayComplete.Broadcast();

	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s SkipText"), *GetOwner()->GetName());
}

FText UDaMouDialogueManagerComponent::GetVisibleText() const
{
	if (!bIsInDialogue)
	{
		return FText::GetEmpty();
	}

	FString VisibleStr = TextDisplayState.FullText.ToString().Left(TextDisplayState.DisplayedCharCount);
	return FText::FromString(VisibleStr);
}

TArray<FDialogueChoice> UDaMouDialogueManagerComponent::GetAvailableChoices()
{
	TArray<FDialogueChoice> Available;

	const FDialogueNode* Current = GetCurrentNode();
	if (!Current)
	{
		return Available;
	}

	for (const FDialogueChoice& Choice : Current->Choices)
	{
		// 无条件总是可用
		if (Choice.Conditions.IsEmpty())
		{
			Available.Add(Choice);
			continue;
		}

		// 检查所有条件
		bool bAllConditionsMet = true;
		for (const FDaMouDialogueCondition& Cond : Choice.Conditions)
		{
			if (!CheckCondition(Cond))
			{
				bAllConditionsMet = false;
				break;
			}
		}

		if (bAllConditionsMet)
		{
			Available.Add(Choice);
		}
	}

	return Available;
}

bool UDaMouDialogueManagerComponent::CheckCondition_Implementation(const FDaMouDialogueCondition& Condition) const
{
	// 默认实现：总是返回 true
	// 外部系统（如 Quest/Inventory）可以通过子类覆盖或监听 OnEffectTriggered 实现具体条件
	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s CheckCondition: Type=%d, Target='%s', Default=true"),
		*GetOwner()->GetName(), static_cast<int32>(Condition.ConditionType), *Condition.TargetID);
	return true;
}

void UDaMouDialogueManagerComponent::ExecuteEffect_Implementation(const FDaMouDialogueEffect& Effect)
{
	// 广播效果由外部系统执行具体逻辑
	// 例如：QuestSystem 监听 OnEffectTriggered，执行 CompleteQuest
	// InventorySystem 监听 OnEffectTriggered，执行 GiveItem
	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s ExecuteEffect: Type=%d, Target='%s', Value=%.1f"),
		*GetOwner()->GetName(), static_cast<int32>(Effect.EffectType), *Effect.TargetID, Effect.Value);

	OnEffectTriggered.Broadcast(Effect);
}

void UDaMouDialogueManagerComponent::MakeChoice(int32 ChoiceIndex)
{
	if (!bIsInDialogue)
	{
		return;
	}

	TArray<FDialogueChoice> Available = GetAvailableChoices();
	if (ChoiceIndex < 0 || ChoiceIndex >= Available.Num())
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] %s MakeChoice: Invalid index %d (available=%d)"),
			*GetOwner()->GetName(), ChoiceIndex, Available.Num());
		return;
	}

	const FDialogueChoice& Choice = Available[ChoiceIndex];

	// 记录历史（Story-004）
	FDaMouDialogueHistoryEntry Entry;
	Entry.NodeID = CurrentNodeID;
	Entry.PlayerChoiceText = Choice.ChoiceText;
	Entry.Timestamp = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	Entry.TriggeredEffects = Choice.Effects;
	History.Add(Entry);

	// 限制历史数量（Story-004）
	if (History.Num() > MaxHistoryEntries)
	{
		History.RemoveAt(0, History.Num() - MaxHistoryEntries);
	}

	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s MakeChoice: Index=%d, Target='%s', Effects=%d, HistoryCount=%d"),
		*GetOwner()->GetName(), ChoiceIndex, *Choice.TargetNodeID, Choice.Effects.Num(), History.Num());

	// 执行选项效果（Story-003）
	for (const FDaMouDialogueEffect& Effect : Choice.Effects)
	{
		ExecuteEffect(Effect);
	}

	// 前进到目标节点
	const FDialogueNode* Next = FindNode(Choice.TargetNodeID);
	if (!Next)
	{
		UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] %s MakeChoice: Target node '%s' not found, ending dialogue"),
			*GetOwner()->GetName(), *Choice.TargetNodeID);
		EndDialogue();
		return;
	}

	CurrentNodeID = Choice.TargetNodeID;
	AutoAdvanceTimer = 0.f;

	// 重置文本显示状态
	TextDisplayState.FullText = Next->DisplayText;
	TextDisplayState.DisplayedCharCount = 0;
	TextDisplayState.RemainingDelay = BaseDisplayDelay;
	TextDisplayState.bIsComplete = false;

	OnDialogueNodeChanged.Broadcast(*Next);
}

void UDaMouDialogueManagerComponent::SerializeDialogue(FDaMouDialogueSaveData& OutSaveData) const
{
	OutSaveData.CurrentNodeID = CurrentNodeID;
	OutSaveData.History = History;
	OutSaveData.DialogueCountMap = DialogueCountMap;

	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s SerializeDialogue: NodeID='%s', HistoryCount=%d"),
		*GetOwner()->GetName(), *CurrentNodeID, History.Num());
}

bool UDaMouDialogueManagerComponent::DeserializeDialogue(const FDaMouDialogueSaveData& InSaveData)
{
	// 恢复历史
	History = InSaveData.History;
	DialogueCountMap = InSaveData.DialogueCountMap;

	// 恢复当前节点（如果存在）
	if (!InSaveData.CurrentNodeID.IsEmpty())
	{
		FDialogueNode* Node = DialogueTable ? DialogueTable->FindRow<FDialogueNode>(FName(InSaveData.CurrentNodeID), nullptr) : nullptr;
		if (Node)
		{
			CurrentNodeID = InSaveData.CurrentNodeID;
			bIsInDialogue = true;
			TextDisplayState.FullText = Node->DisplayText;
			TextDisplayState.DisplayedCharCount = Node->DisplayText.Len();
			TextDisplayState.RemainingDelay = 0.f;
			TextDisplayState.bIsComplete = true;

			UE_LOG(LogDaMouDialogue, Log, TEXT("[Dialogue] %s DeserializeDialogue: Restored NodeID='%s'"), *GetOwner()->GetName(), *CurrentNodeID);
			OnDialogueNodeChanged.Broadcast(*Node);
			return true;
		}
		else
		{
			UE_LOG(LogDaMouDialogue, Warning, TEXT("[Dialogue] %s DeserializeDialogue: Node '%s' not found, dialogue not restored"),
				*GetOwner()->GetName(), *InSaveData.CurrentNodeID);
			CurrentNodeID = TEXT("");
			bIsInDialogue = false;
			return false;
		}
	}

	CurrentNodeID = TEXT("");
	bIsInDialogue = false;
	return true;
}

int32 UDaMouDialogueManagerComponent::GetDialogueCount(const FString& NPCID) const
{
	if (const int32* Count = DialogueCountMap.Find(NPCID))
	{
		return *Count;
	}
	return 0;
}

void UDaMouDialogueManagerComponent::SetCurrentNPCID(const FString& NPCID)
{
	CurrentNPCID = NPCID;
	UE_LOG(LogDaMouDialogue, Verbose, TEXT("[Dialogue] %s SetCurrentNPCID: NPC='%s'"), *GetOwner()->GetName(), *NPCID);
}
