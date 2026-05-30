// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DaMouCombatComponent.generated.h"

class UDaMouStanceSystemComponent;
class UDaMouAudioSystemComponent;

/**
 * 战斗组件（combat-parry-system Story-004）。
 *
 * 职责：
 *   - 持玩家架势组件（PlayerStance）和敌人架势组件（EnemyStance）引用
 *   - TriggerParrySuccess() / TriggerParryFailed() 驱动架势更新
 *   - Counter 条件检查 + 敌人架势-15
 *
 * 集成方式：
 *   - 在 Character 或 Controller 中获取双方 StanceSystemComponent 引用并 Set
 *   - 当弹反事件触发时调用 TriggerParrySuccess/TriggerParryFailed
 *
 * ADR-0003 / ADR-0009 集成点：
 *   - 弹反成功（普通）：架势+15
 *   - 弹反成功（Counter）：架势+25，敌人架势-15，广播 Counter
 *   - 弹反失败：架势-20
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouCombatComponent();

	/**
	 * 设置玩家架势组件引用。
	 * 通常在 BeginPlay 或初始化时由 Character/Controller 调用。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	void SetPlayerStance(UDaMouStanceSystemComponent* StanceComp);

	/**
	 * 设置敌人架势组件引用。
	 * 用于 Counter 触发时修改敌人架势。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	void SetEnemyStance(UDaMouStanceSystemComponent* StanceComp);

	/**
	 * 设置音效系统组件引用。
	 * 用于弹反成功/失败时触发音效。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	void SetAudioSystem(UDaMouAudioSystemComponent* AudioComp);

	/**
	 * 弹反成功处理（Story-004）。
	 * 检查 Counter 条件并更新架势：
	 *   - Counter（自己架势>=70 且 敌人架势<=30）：自己+25，敌人-15，广播 Counter
	 *   - 普通弹反：自己+15
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	void TriggerParrySuccess();

	/**
	 * 弹反失败处理（Story-004）。
	 * 玩家架势-20。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	void TriggerParryFailed();

	/** 获取当前敌人架势值（用于外部查询） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Combat")
	float GetEnemyStanceValue() const;

protected:
	virtual void BeginPlay() override;

public:
	/**
	 * Counter 触发时广播。
	 * 通知伤害计算系统应用弹反伤害×1.5 加成。
	 * 由 TriggerParrySuccess 在 Counter 条件满足时触发。
	 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Combat")
	FDaMouCounterTriggeredSignature OnCounterTriggered;

protected:
	/** 玩家架势组件 */
	UPROPERTY()
	TObjectPtr<UDaMouStanceSystemComponent> PlayerStance;

	/** 敌人架势组件 */
	UPROPERTY()
	TObjectPtr<UDaMouStanceSystemComponent> EnemyStance;

	/** 音效系统组件（Story-006 Audio Integration） */
	UPROPERTY()
	TObjectPtr<UDaMouAudioSystemComponent> AudioSystem;
};
