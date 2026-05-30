// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/DataTable.h"
#include "DaMouDialogueManagerComponent.generated.h"

class UDataTable;
struct FDialogueNode;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDaMouDialogueNodeChanged, const FDialogueNode&, Node);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouDialogueEnded);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouTextDisplayComplete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDaMouVisibleTextChanged, const FText&, VisibleText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDaMouDialogueEffectTriggered, const FDaMouDialogueEffect&, Effect);

/**
 * 文本显示状态（Story-002）。
 */
USTRUCT(BlueprintType)
struct FDmTextDisplayState
{
	GENERATED_BODY()

	/** 完整文本 */
	UPROPERTY()
	FText FullText;

	/** 已显示的字符数 */
	UPROPERTY()
	int32 DisplayedCharCount = 0;

	/** 下一字符的剩余延迟 */
	UPROPERTY()
	float RemainingDelay = 0.f;

	/** 是否显示完成 */
	UPROPERTY()
	bool bIsComplete = false;
};

/**
 * 对话管理器组件（dialogue-system Story-001 + Story-002）。
 *
 * 职责：
 *   - 从 UE5 Data Table 加载对话树
 *   - 查找和导航对话节点
 *   - 管理对话状态（当前节点、开始、推进、结束）
 *   - 文本逐字显示（Story-002：base_delay + char_delay 公式）
 *
 * 使用方式：
 *   1. 在蓝图或构造函数中设置 DialogueTable（指向对话 Data Table 资产）
 *   2. 调用 StartDialogue(StartNodeID) 开始对话
 *   3. 监听 OnDialogueNodeChanged 广播获取当前节点
 *   4. 监听 OnVisibleTextChanged 获取逐字显示的文本更新
 *   5. 调用 SkipText() 跳过已读文本，或等待自动前进
 *
 * ADR-0006 §Dialogue Storage：
 *   Data Table 每行对应一个 FDialogueNode，NodeID 是主键。
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouDialogueManagerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouDialogueManagerComponent();

	/**
	 * 设置对话 Data Table。
	 * 通常在 BeginPlay 或构造函数中调用。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void SetDialogueTable(UDataTable* InTable);

	/**
	 * 开始对话。
	 * @param StartNodeID 起始节点 ID
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void StartDialogue(const FString& StartNodeID);

	/**
	 * 推进到下一节点（无选项时自动调用，或玩家主动调用）。
	 * 如果当前节点有选项，调用此方法不会前进，而是等待 SelectChoice。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void AdvanceToNext();

	/**
	 * 玩家选择选项。
	 * @param ChoiceIndex 选项索引（从 0 开始）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void SelectChoice(int32 ChoiceIndex);

	/**
	 * 结束对话。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void EndDialogue();

	/**
	 * 查找节点（供外部使用）。
	 * @param NodeID 节点 ID
	 * @return 找到的节点指针，未找到返回 nullptr
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue")
	const FDialogueNode* FindNode(const FString& NodeID) const;

	/** 获取当前节点 ID */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue")
	FString GetCurrentNodeID() const { return CurrentNodeID; }

	/** 获取当前节点 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue")
	const FDialogueNode* GetCurrentNode() const;

	/** 对话是否在进行中 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue")
	bool IsInDialogue() const { return bIsInDialogue; }

	/**
	 * 跳过已显示文本，直接显示全部（Story-002）。
	 * 如果文本已完成，不做任何事。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void SkipText();

	/** 获取当前可见文本 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue")
	FText GetVisibleText() const;

	/**
	 * 获取可用选项列表（Story-003）。
	 * 只返回满足条件的选项。
	 * 需要外部系统（如 Quest/Inventory）通过 SetExternalConditionChecker 设置条件检查器。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	TArray<FDialogueChoice> GetAvailableChoices();

	/**
	 * 检查条件是否满足（Story-003）。
	 * 由外部系统（如 Quest/Inventory）调用，实现具体条件判断。
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "DaMou|Dialogue|Condition")
	bool CheckCondition(const FDaMouDialogueCondition& Condition) const;

	/**
	 * 执行效果（Story-003）。
	 * 由外部系统（如 Quest/Inventory）调用，实现具体效果。
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "DaMou|Dialogue|Effect")
	void ExecuteEffect(const FDaMouDialogueEffect& Effect);

	/**
	 * 选择某个选项（Story-003）。
	 * 会触发条件检查和效果执行。
	 * @param ChoiceIndex 选项索引（从 GetAvailableChoices 返回的列表中的索引）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue")
	void MakeChoice(int32 ChoiceIndex);

	/**
	 * 序列化对话状态到存档数据（Story-004）。
	 * 用于存档时保存当前对话进度。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue|Save")
	void SerializeDialogue(FDaMouDialogueSaveData& OutSaveData) const;

	/**
	 * 反序列化存档数据恢复对话状态（Story-004）。
	 * @return 是否成功恢复（节点不存在时返回 false）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue|Save")
	bool DeserializeDialogue(const FDaMouDialogueSaveData& InSaveData);

	/**
	 * 获取对话历史（Story-004）。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue|History")
	const TArray<FDaMouDialogueHistoryEntry>& GetDialogueHistory() const { return History; }

	/**
	 * 获取与指定NPC的对话次数（Story-004）。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Dialogue|History")
	int32 GetDialogueCount(const FString& NPCID) const;

	/**
	 * 设置当前NPC ID（Story-004）。
	 * 应在 StartDialogue 之前调用，用于追踪对话次数。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Dialogue|History")
	void SetCurrentNPCID(const FString& NPCID);

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	/** 节点变化时广播（参数：当前节点） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Dialogue")
	FDaMouDialogueNodeChanged OnDialogueNodeChanged;

	/** 对话结束时广播 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Dialogue")
	FDaMouDialogueEnded OnDialogueEnded;

	/** 文本显示完成时广播（Story-002） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Dialogue")
	FDaMouTextDisplayComplete OnTextDisplayComplete;

	/** 可见文本更新时广播（参数：当前可见文本，Story-002） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Dialogue")
	FDaMouVisibleTextChanged OnVisibleTextChanged;

	/** 效果触发时广播（Story-003），外部系统监听此事件执行具体效果 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Dialogue")
	FDaMouDialogueEffectTriggered OnEffectTriggered;

public:
	/** 对话 Data Table */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Dialogue")
	TObjectPtr<UDataTable> DialogueTable;

	/** 初始延迟（秒，Story-002） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Dialogue|TextDisplay", meta = (ClampMin = "0"))
	float BaseDisplayDelay = 0.5f;

	/** 每字符延迟（秒，Story-002：30ms） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Dialogue|TextDisplay", meta = (ClampMin = "0"))
	float CharDisplayDelay = 0.03f;

	/** 自动前进延迟（秒，Story-002：3s） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Dialogue|TextDisplay", meta = (ClampMin = "0"))
	float AutoAdvanceDelay = 3.f;

	/** 历史记录上限（Story-004，防止内存溢出） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Dialogue|History", meta = (ClampMin = "10"))
	int32 MaxHistoryEntries = 100;

private:
	/** 当前节点 ID */
	UPROPERTY()
	FString CurrentNodeID;

	/** 对话是否在进行中 */
	UPROPERTY()
	bool bIsInDialogue = false;

	/** 文本显示状态（Story-002） */
	UPROPERTY()
	FDmTextDisplayState TextDisplayState;

	/** 自动前进计时器（Story-002） */
	float AutoAdvanceTimer = 0.f;

	/** 对话历史（Story-004） */
	UPROPERTY()
	TArray<FDaMouDialogueHistoryEntry> History;

	/** NPC对话次数映射（Story-004） */
	UPROPERTY()
	TMap<FString, int32> DialogueCountMap;

	/** 当前NPC ID（用于对话结束时记录次数） */
	FString CurrentNPCID;
};
