// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DaMouDialogueTypes.generated.h"

/**
 * 条件类型枚举（Story-003 Choice Filtering）。
 */
UENUM(BlueprintType)
enum class EDaMouDialogueConditionType : uint8
{
	QuestActive      UMETA(DisplayName = "任务进行中"),
	QuestComplete    UMETA(DisplayName = "任务已完成"),
	HasItem         UMETA(DisplayName = "持有物品"),
	StanceLevel     UMETA(DisplayName = "架势等级"),
	DialogueCount    UMETA(DisplayName = "对话次数")
};

/**
 * 效果类型枚举（Story-003 Effects）。
 */
UENUM(BlueprintType)
enum class EDaMouDialogueEffectType : uint8
{
	GiveItem         UMETA(DisplayName = "给予物品"),
	RemoveItem      UMETA(DisplayName = "移除物品"),
	CompleteQuest   UMETA(DisplayName = "完成任务"),
	FailQuest       UMETA(DisplayName = "任务失败"),
	SetNPCState     UMETA(DisplayName = "设置NPC状态"),
	SetVariable     UMETA(DisplayName = "设置变量")
};

/**
 * 条件结构（Story-003 Choice Filtering）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDialogueCondition
{
	GENERATED_BODY()

	/** 条件类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Condition")
	EDaMouDialogueConditionType ConditionType = EDaMouDialogueConditionType::QuestActive;

	/** 条件目标ID（如任务ID、物品ID） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Condition")
	FString TargetID;

	/** 条件值（如架势等级、物品数量） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Condition")
	float RequiredValue = 0.f;
};

/**
 * 效果结构（Story-003 Effects）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDialogueEffect
{
	GENERATED_BODY()

	/** 效果类型 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Effect")
	EDaMouDialogueEffectType EffectType = EDaMouDialogueEffectType::GiveItem;

	/** 效果目标ID（如物品ID、任务ID） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Effect")
	FString TargetID;

	/** 效果值（如物品数量） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Effect")
	float Value = 0.f;
};

/**
 * 对话选项结构（ADR-0006 §Dialogue Node）。
 * 每个选项包含显示文本、目标节点ID、条件判断和效果列表。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDialogueChoice
{
	GENERATED_BODY()

	/** 选项显示文本 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText ChoiceText;

	/** 点击后跳转的目标节点ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString TargetNodeID;

	/** 显示此选项的条件列表（全部满足才显示） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Condition")
	TArray<FDaMouDialogueCondition> Conditions;

	/** 选择此选项后触发的效果列表（Story-003） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Effect")
	TArray<FDaMouDialogueEffect> Effects;
};

/**
 * 对话节点结构（ADR-0006 §Dialogue Node）。
 * 存储在 UE5 Data Table 中，每行一个节点。
 *
 * 字段说明：
 *   - NodeID：唯一标识（主键）
 *   - SpeakerID：说话者 ID（"Player" 或 NPC ID）
 *   - DisplayText：显示给玩家的文本
 *   - Choices：选项列表（空=无选项，自动前进）
 *   - NextNodeID：无选项时的自动跳转节点
 *   - NodeConditions：满足条件才显示此节点（可选）
 *   - NodeEffects：进入节点时触发的效果列表（可选）
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDialogueNode : public FTableRowBase
{
	GENERATED_BODY()

	/** 节点唯一标识 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString NodeID;

	/** 说话者 ID（"Player" 或 NPC ID） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString SpeakerID;

	/** 显示给玩家的文本 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FText DisplayText;

	/** 选项列表（空=无选择，自动前进） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	TArray<FDialogueChoice> Choices;

	/** 无选项时的自动跳转节点ID（空=结束对话） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue")
	FString NextNodeID;

	/** 显示此节点的条件（可选） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Condition")
	TArray<FDaMouDialogueCondition> NodeConditions;

	/** 进入节点时触发的效果（可选） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Effect")
	TArray<FDaMouDialogueEffect> NodeEffects;
};

/**
 * 对话历史条目（Story-004 History）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDialogueHistoryEntry
{
	GENERATED_BODY()

	/** 节点ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|History")
	FString NodeID;

	/** 玩家选择的选项文本（如果玩家做了选择） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|History")
	FText PlayerChoiceText;

	/** 游戏内时间戳 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|History")
	float Timestamp = 0.f;

	/** 触发过的效果列表 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|History")
	TArray<FDaMouDialogueEffect> TriggeredEffects;
};

/**
 * 对话状态存档数据（Story-004 Save/Load）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDialogueSaveData
{
	GENERATED_BODY()

	/** 当前对话节点ID */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Save")
	FString CurrentNodeID;

	/** 对话历史 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Save")
	TArray<FDaMouDialogueHistoryEntry> History;

	/** NPC对话次数映射（NPC ID → 对话次数） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialogue|Save")
	TMap<FString, int32> DialogueCountMap;
};
