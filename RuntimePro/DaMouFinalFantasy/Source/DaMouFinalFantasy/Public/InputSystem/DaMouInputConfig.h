// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "InputSystem/EInputContextType.h"
#include "DaMouInputConfig.generated.h"

class UInputMappingContext;
class UInputAction;

/**
 * 单个 Context 的配置条目：Context 资产 + 默认优先级
 * 优先级从 DaMouInput 命名空间常量读取，但允许设计师在 Editor 里微调。
 */
USTRUCT(BlueprintType)
struct FDaMouInputContextEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	EInputContextType ContextType = EInputContextType::Exploration;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MappingContext = nullptr;

	/** 0 = 使用 DaMouInput:: 命名空间默认值；>0 = 覆盖 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input", meta = (ClampMin = "0"))
	int32 PriorityOverride = 0;
};

/**
 * 输入配置主资产：持有 4 个 Context 和命名 Input Action 的引用。
 * 由 UDaMouInputSubsystem 在玩家初始化时加载。
 *
 * 用法：在 Editor 中创建一个实例（如 DA_DaMouInputConfig），
 * 在 DefaultGame.ini 或 PlayerController 里引用它。
 */
UCLASS(BlueprintType)
class DAMOUFINALFANTASY_API UDaMouInputConfig : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** 所有 Input Mapping Context 条目（应覆盖 4 种 EInputContextType） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Contexts")
	TArray<FDaMouInputContextEntry> Contexts;

	/** ========== 战斗/探索动作 ========== */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Movement")
	TObjectPtr<UInputAction> MoveAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> AttackAction = nullptr;

	/**
	 * 弹反：使用 ETriggerEvent::Started，不缓冲，帧精确。
	 * 配置 IA 时请把 Triggers 留空或仅用 Pressed；不要加 Hold/Pulse。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> ParryAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Combat")
	TObjectPtr<UInputAction> DodgeAction = nullptr;

	/** ========== 对话/菜单动作 ========== */

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Dialogue")
	TObjectPtr<UInputAction> SelectAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Menu")
	TObjectPtr<UInputAction> NavigateAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Menu")
	TObjectPtr<UInputAction> ConfirmAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Actions|Menu")
	TObjectPtr<UInputAction> CancelAction = nullptr;

	/** 在指定 ContextType 查找 MappingContext；未找到返回 nullptr */
	UFUNCTION(BlueprintPure, Category = "Input")
	UInputMappingContext* FindContext(EInputContextType ContextType) const;

	/** 读取某个 Context 的生效优先级（Override > 0 则取 Override，否则取命名空间默认值） */
	UFUNCTION(BlueprintPure, Category = "Input")
	int32 GetEffectivePriority(EInputContextType ContextType) const;

	/** 验证配置完整性：4 个 Context 都非空、主要 IA 都非空。仅 Editor 用。 */
	bool IsValidConfig(FString& OutError) const;
};
