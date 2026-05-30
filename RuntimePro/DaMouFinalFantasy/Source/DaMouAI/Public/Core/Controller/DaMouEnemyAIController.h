// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "DaMouEnemyAIController.generated.h"

class ADaMouCharacterBase;
class UDaMouCurrentTargetComponent;
class UGameplayAbility;

/**
 * 敌人 AIController 基类（ADR-0011 §DaMouAI 第一刀落地）。
 *
 * 职责（当前阶段：最小可玩 AI）：
 *   - OnPossess 时拿 ControlledCharacter（ADaMouCharacterBase 或派生类）的引用
 *   - 给 Pawn 挂 UDaMouCurrentTargetComponent（如果没有），让 EnemyAttack Ability 能读
 *   - Tick：
 *       1) 感知：World 第一个 PlayerController 的 Pawn 在 PerceptionRadius 内吗？
 *       2) 写入：SetCurrentTarget(看到的玩家 / nullptr)
 *       3) 决策：看到目标 + cooldown 走完 → TryActivateAbilityByClass(EnemyAttackAbility)
 *
 * 不在本类做的事（后面 ADR 落实）：
 *   - 行为树 / Blackboard（要 BlackboardData 资产，留 Editor 期）
 *   - Pathfinding / 移动（NavMesh + MoveTo，先固定站桩）
 *   - 复杂感知（视线遮挡、声音、记忆衰减）
 *
 * 蓝图派生路径（设计师在 Editor 配）：
 *   BP_EnemyAIController extends ADaMouEnemyAIController
 *     - 配 EnemyAttackAbility = BP_Ability_EnemyAttack
 *     - 配 PerceptionRadius / AttackCooldownSec
 *
 * 然后在 BP_DaMouEnemyCharacter 的 AIControllerClass 配 BP_EnemyAIController。
 */
UCLASS()
class DAMOUAI_API ADaMouEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ADaMouEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void Tick(float DeltaSeconds) override;

	/** 取被控的 Character（类型化访问）；不属于 Combat Character 时返回 null */
	UFUNCTION(BlueprintPure, Category = "DaMou|AI")
	ADaMouCharacterBase* GetControlledCharacter() const;

	/** 当前是否锁定到目标（Tick 感知输出，调试/UI/单测可读） */
	UFUNCTION(BlueprintPure, Category = "DaMou|AI")
	bool HasTarget() const;

	/**
	 * 单测/Debug 钩子：强制 Tick 一次决策逻辑（不靠 Engine Tick）。
	 * 返回这一帧是否触发了攻击。
	 */
	bool DebugTickDecision(float DeltaSeconds);

	/** 感知半径（米）。Tick 内对玩家做距离 ≤ 此值检测。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|AI", meta = (ClampMin = "0.5"))
	float PerceptionRadius = 500.f;

	/** 攻击冷却（秒）。Tick 内 cooldown 走完 + 有目标才 TryActivate。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|AI", meta = (ClampMin = "0.1"))
	float AttackCooldownSec = 2.f;

	/** 攻击 Ability class —— 蓝图派生指向 BP_Ability_EnemyAttack。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|AI")
	TSubclassOf<UGameplayAbility> EnemyAttackAbility;

protected:
	/** 派生类可重写做"Possess 后初始化 BT/Perception"等动作。默认 no-op。 */
	virtual void OnControlledCharacterPossessed(ADaMouCharacterBase* InCharacter) {}

private:
	/** 上次成功 TryActivate 的时间（World seconds），用于 cooldown 判定。 */
	float LastAttackTime = -TNumericLimits<float>::Max();

	/** 上次 Tick 看到的目标（写到 UDaMouCurrentTargetComponent 的弱引用，本字段只做调试） */
	TWeakObjectPtr<AActor> LastSeenTarget;

	/** 同时缓存 Target 组件指针，避免每 Tick FindComponentByClass。 */
	TWeakObjectPtr<UDaMouCurrentTargetComponent> CachedTargetComp;
};
