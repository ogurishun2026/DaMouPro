// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/TimelineComponent.h"
#include "PaperFlipbookComponent.h"
#include "DaMouPaperFlipbookComponent.generated.h"

class UPaperFlipbook;

/**
 * Paper2D 动画状态枚举。
 * 用于标识角色当前动画状态，驱动 Flipbook 切换。
 */
UENUM(BlueprintType)
enum class EDaMouAnimState : uint8
{
	NormalIdle    UMETA(DisplayName = "Normal Idle"),
	CombatIdle    UMETA(DisplayName = "Combat Idle"),
	Attack        UMETA(DisplayName = "Attack"),
	Parry         UMETA(DisplayName = "Parry"),
	Hit           UMETA(DisplayName = "Hit"),
	Dead          UMETA(DisplayName = "Dead")
};

/**
 * Paper2D 动画配置数据（与 DaMouFlipbookConfig 配套使用）。
 */
USTRUCT(BlueprintType)
struct FDmFlipbookEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	EDaMouAnimState State = EDaMouAnimState::NormalIdle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Animation")
	TObjectPtr<UPaperFlipbook> Flipbook = nullptr;
};

/**
 * Paper2D Flipbook 动画组件（Paper2D 动画系统 Story-002）。
 *
 * 职责：
 *   - 持 PaperFlipbookComponent 播放 2D 序列帧动画
 *   - 持动画状态机，根据 EDaMouAnimState 切换 Flipbook
 *   - 与 DaMouCombatTags 配合，战斗状态变化时自动切换动画
 *
 * 使用方式：
 *   - 作为子对象添加到 DaMouCharacterBase（或其蓝图子类）
 *   - 配置 FlipbookMap（每个 EDaMouAnimState 对应一个 Flipbook 资产）
 *   - 调用 SetAnimState() 切换动画状态
 *   - AnimationTable.csv 提供默认配置，Python 脚本创建 Flipbook 资产
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouPaperFlipbookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouPaperFlipbookComponent();

	/**
	 * 切换动画状态。
	 * 会自动查找对应 State 的 Flipbook 并播放。
	 *
	 * @param NewState 新的动画状态
	 * @param bForceRestart 是否强制从头播放（即使当前已经是该状态）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Animation")
	void SetAnimState(EDaMouAnimState NewState, bool bForceRestart = false);

	/**
	 * 获取当前动画状态。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Animation")
	EDaMouAnimState GetAnimState() const { return CurrentState; }

	/**
	 * 设置战斗模式（影响 idle 动画切换）。
	 * bInCombat=true → CombatIdle，bInCombat=false → NormalIdle。
	 *
	 * 典型调用时机：
	 *   - 敌人进入感知范围时由 AI Controller 调 SetInCombat(true)
	 *   - 玩家脱离战斗时由 GameplayAbility 或 StateMachine 调 SetInCombat(false)
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Animation")
	void SetInCombat(bool bInCombat);

	/**
	 * 获取当前是否为战斗模式。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Animation")
	bool IsInCombat() const { return bInCombat; }

	/**
	 * 获取内部 PaperFlipbookComponent（用于蓝图访问 Transform 等）。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Animation")
	UPaperFlipbookComponent* GetFlipbookComponent() const { return FlipbookComponent; }

protected:
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;

private:
	/** 查找并播放指定状态的 Flipbook */
	void PlayFlipbookForState(EDaMouAnimState State, bool bForceRestart);

public:
	/**
	 * 动画状态 → Flipbook 资产映射。
	 * 在蓝图或 CSV 配置（待扩展）。
	 *
	 * Idle 动画会在 SetInCombat() 时自动切换。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Animation", meta = (TitleProperty = "State"))
	TArray<FDmFlipbookEntry> FlipbookMap;

	/**
	 * 默认帧率（当 Flipbook 未指定时使用）。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Animation", meta = (UIMin = "1", UIMax = "60"))
	float DefaultFramesPerSecond = 10.f;

	/** 动画状态变化时广播（参数：旧状态，新状态） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Animation")
	FOnTimelineFloat OnAnimStateChanged;

protected:
	/** 当前动画状态 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Animation")
	EDaMouAnimState CurrentState = EDaMouAnimState::NormalIdle;

	/** 是否处于战斗模式（影响 idle 动画） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Animation")
	bool bInCombat = false;

private:
	/** 内部 PaperFlipbookComponent */
	UPROPERTY()
	TObjectPtr<UPaperFlipbookComponent> FlipbookComponent;
};
