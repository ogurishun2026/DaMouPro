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
struct FGameplayCueParameters;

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

private:
	FGameplayTag LastReceivedCueTag;
	int32        ReceivedCueCount = 0;
};
