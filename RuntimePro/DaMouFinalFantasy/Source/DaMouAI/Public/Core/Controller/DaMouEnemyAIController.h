// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "DaMouEnemyAIController.generated.h"

class ADaMouCharacterBase;

/**
 * 敌人 AIController 基类（ADR-0011 §DaMouAI 第一刀落地）。
 *
 * 职责：
 *   - OnPossess 时取 ControlledCharacter（ADaMouCharacterBase 或派生类）的引用
 *   - 后续派生类挂 BehaviorTree / Perception / TaskList
 *
 * 当前空骨架：仅暴露 GetControlledCharacter() helper + OnPossess hook。
 * 不引入 BT / Perception 配置（需 BlackboardData / BehaviorTree 资产，留 Editor）。
 *
 * 蓝图派生路径（设计师在 Editor 配）：
 *   BP_EnemyAIController extends ADaMouEnemyAIController
 *     - SetGenericTeamId
 *     - Run BehaviorTree(BT_EnemyMelee)
 *     - 挂 AIPerception
 *
 * 然后在 BP_DaMouEnemyCharacter 的 AIControllerClass 配 BP_EnemyAIController。
 * 这样 Combat 模块不需要反向依赖 AI 模块（ADR-0011 §依赖规则）。
 */
UCLASS()
class DAMOUAI_API ADaMouEnemyAIController : public AAIController
{
	GENERATED_BODY()

public:
	ADaMouEnemyAIController();

	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

	/** 取被控的 Character（类型化访问）；不属于 Combat Character 时返回 null */
	UFUNCTION(BlueprintPure, Category = "DaMou|AI")
	ADaMouCharacterBase* GetControlledCharacter() const;

protected:
	/** 派生类可重写做"Possess 后初始化 BT/Perception"等动作。默认 no-op。 */
	virtual void OnControlledCharacterPossessed(ADaMouCharacterBase* InCharacter) {}
};
