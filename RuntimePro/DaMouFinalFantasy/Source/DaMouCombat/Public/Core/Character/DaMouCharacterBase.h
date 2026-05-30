// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GameplayCueInterface.h"
#include "DaMouCharacterBase.generated.h"

class UAbilitySystemComponent;
class UDaMouAttributeSet;
class UGameplayAbility;
class UDaMouPaperFlipbookComponent;
struct FGameplayCueParameters;

/** 受击事件（蓝图可订阅做血条/受击反馈/震屏）。Amount > 0；Instigator 可能为 nullptr。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDaMouOnDamageTaken, float, Amount, AActor*, Instigator);

/** 死亡事件（Health 从 >0 落到 ≤0 时恰触发一次；之后再受伤不重复广播）。 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouOnDied);

/**
 * 项目所有可战斗 Character 的 C++ 基类（ADR-0014 §Open Items）。
 *
 * 持有 ASC + AttributeSet 子对象，单机阶段 OwnerActor==AvatarActor==self。
 * Player 与 Enemy 分别派生此基类（PlayerCharacter 在 Game 壳模块，
 * EnemyCharacter 在本模块）。
 *
 * 不在本基类做的事：
 *   - 输入绑定（PlayerCharacter 自己接 EnhancedInput）
 *   - AI 决策（EnemyCharacter 自己接 BT/AIController）
 *   - 网络模式（单机阶段 bReplicates=false，未来联机时切 Mixed）
 *
 * 单机模式：ASC ReplicationMode = Minimal，bReplicates = false。
 */
UCLASS(Abstract)
class DAMOUCOMBAT_API ADaMouCharacterBase : public ACharacter, public IAbilitySystemInterface, public IGameplayCueInterface
{
	GENERATED_BODY()

public:
	ADaMouCharacterBase();

	//~ IAbilitySystemInterface
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	//~ End IAbilitySystemInterface

	//~ IGameplayCueInterface — 接收 ASC->ExecuteGameplayCue 的回调路由。
	// 当前阶段所有 cue 走 C++ 占位 handler；未来美术资产到位用蓝图 Cue Notify 覆盖。
	virtual void HandleGameplayCue(UObject* Self, FGameplayTag GameplayCueTag, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters) override;
	//~ End IGameplayCueInterface

	/** 类型化访问（避免外部强转） */
	UDaMouAttributeSet* GetAttributeSet() const { return AttributeSet; }

	/**
	 * 测试钩子：上次接收到的 Cue Tag。每次 HandleGameplayCue 触发时更新。
	 * 用于单测验证 Cue 路径打通；运行时不影响行为。
	 */
	FGameplayTag GetLastReceivedCueTag() const { return LastReceivedCueTag; }
	int32        GetReceivedCueCount() const  { return ReceivedCueCount; }

	/**
	 * 受击/死亡事件出口。蓝图（HUD/受击 VFX）+ AI（仇恨/反击）可订阅。
	 *
	 * 触发源：UDaMouAttributeSet::PostGameplayEffectExecute 通过 NotifyDamageTaken
	 * 回调到此（GAS PostExecute 路径，不走 Cue / 不走 Tag），确保任何
	 * Apply 路径（普攻/弹反/未来的环境伤害）都能广播。
	 *
	 * OnDied 只触发一次（用 bDeathBroadcasted 哨兵防重入），二次伤害不重复广播。
	 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Combat")
	FDaMouOnDamageTaken OnDamageTaken;

	UPROPERTY(BlueprintAssignable, Category = "DaMou|Combat")
	FDaMouOnDied OnDied;

	/**
	 * 由 AttributeSet 在 PostGameplayEffectExecute 调用：通知本 Character
	 * 一次伤害落地。Amount > 0 时广播 OnDamageTaken；NewHealth ≤ 0 且 prev > 0
	 * 时广播 OnDied（去重）。
	 *
	 * 不允许蓝图覆盖此函数（伤害广播必须经过 GAS 真实流程）。
	 */
	void NotifyDamageTaken(float Amount, float NewHealth, AActor* DamageInstigator);

	/** 调试/UI 用：是否已死亡（OnDied 已触发过）。 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Combat")
	bool IsDead() const { return bDeathBroadcasted; }

	/**
	 * 动画状态控制（Paper2D 动画系统 Story-002）。
	 * 切换角色当前动画状态，会驱动 PaperFlipbookComponent 播放对应 Flipbook。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Animation")
	void SetAnimState(EDaMouAnimState NewState, bool bForceRestart = false);

	/**
	 * 设置战斗模式（影响 idle 动画切换）。
	 * bInCombat=true → CombatIdle，bInCombat=false → NormalIdle。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Animation")
	void SetInCombat(bool bInCombat);

	/** 获取 PaperFlipbookComponent（快捷访问） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Animation")
	UDaMouPaperFlipbookComponent* GetPaperFlipbookComp() const { return PaperFlipbookComp; }

protected:
	virtual void BeginPlay() override;

	/**
	 * BeginPlay 时由本基类 GiveAbility 的默认 ability 列表。
	 * 派生蓝图配置具体技能类（如 BP_DaMouAbility_Attack）。
	 * 服务器权威：仅在 HasAuthority() 时发放。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Abilities")
	TArray<TSubclassOf<UGameplayAbility>> DefaultAbilities;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|GAS")
	TObjectPtr<UDaMouAttributeSet> AttributeSet;

	/**
	 * Paper2D 动画组件。
	 * 由蓝图或 CSV 配置 FlipbookMap（AnimationTable.csv）驱动 idle / attack 等动画状态。
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Animation")
	TObjectPtr<UDaMouPaperFlipbookComponent> PaperFlipbookComp;

private:
	FGameplayTag LastReceivedCueTag;
	int32        ReceivedCueCount = 0;

	/** OnDied 是否已触发过（防 Health 反复探 0 重复广播） */
	bool bDeathBroadcasted = false;
};
