// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/GAS/Abilities/DaMouAbility_Attack.h"
#include "DaMouAbility_EnemyAttack.generated.h"

/**
 * 敌人攻击 Ability（ADR-0011 §DaMouAI / ADR-0014 §3）。
 *
 * 与 Player 的 _Attack 区别：
 *   - 玩家版目标解析依赖 EventData->Target（由 EnhancedInput → Ability 路径不带 target）
 *   - 敌人版**目标由本 ability 主动解析**：Avatar Pawn 的 Controller（AIController）
 *     在派生类或 AI 决策层缓存"当前目标 Pawn"，本 Ability 通过
 *     IDaMouAITargetProvider 接口取出 Target ASC
 *
 * 路径：
 *   AI Tick 决定要打 → Controller->TryActivateAbilityByClass(此类) → EventData=null
 *   → GetAttackTargetASC 从 Owner Actor 上的 UDaMouCurrentTargetComponent 取出 target
 *
 * 这样：
 *   - Combat 模块不依赖 AI 模块（ADR-0011 §依赖规则）
 *   - DaMouAI 在 Pawn 上挂 UDaMouCurrentTargetComponent 缓存目标即可（弱耦合）
 */
UCLASS(Abstract, Blueprintable)
class DAMOUCOMBAT_API UDaMouAbility_EnemyAttack : public UDaMouAbility_Attack
{
	GENERATED_BODY()

public:
	UDaMouAbility_EnemyAttack();

protected:
	/**
	 * 重写：从 Avatar Actor 上的 UDaMouCurrentTargetComponent 取目标 ASC。
	 * 找不到组件 / Target 为空时返回 nullptr，基类逻辑会 EndAbility(Cancelled) — 安全。
	 */
	virtual UAbilitySystemComponent* GetAttackTargetASC(const FGameplayEventData* TriggerEventData) const override;
};
