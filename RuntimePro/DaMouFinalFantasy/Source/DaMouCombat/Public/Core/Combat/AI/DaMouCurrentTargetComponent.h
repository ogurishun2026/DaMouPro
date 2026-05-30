// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DaMouCurrentTargetComponent.generated.h"

/**
 * 当前目标缓存组件（ADR-0011 §依赖规则的弱耦合桥）。
 *
 * 用途：让 DaMouAI（写入端）和 DaMouCombat 的 EnemyAttack Ability（读取端）
 * 都能在 Pawn 上找到"当前要打的 Actor"，而不需要 Combat 引用 AI 模块。
 *
 * 写入：DaMouAI 的 AIController 在感知/决策时调 SetCurrentTarget(Player)
 * 读取：UDaMouAbility_EnemyAttack::GetAttackTargetASC 取 GetCurrentTargetASC()
 *
 * 设计权衡：
 *   - 不用 AIController 上的 BlackboardComponent：那是 BehaviorTree 路径，
 *     当前阶段 AI 是手写 Tick + 简单状态机，要加 BB 只为传一个 target 太重
 *   - 不用 GameplayTag-based "TargetActor"：Tag 系统不传 Actor 引用
 *   - WeakObjectPtr：目标可能死亡/销毁，避免 dangling
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouCurrentTargetComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouCurrentTargetComponent();

	/** 设置当前目标。可以传 nullptr 清空。 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|AI")
	void SetCurrentTarget(AActor* InTarget);

	/** 取当前目标 Actor（已死亡或已销毁返回 nullptr）。 */
	UFUNCTION(BlueprintPure, Category = "DaMou|AI")
	AActor* GetCurrentTarget() const;

	/** 取当前目标的 ASC（IAbilitySystemInterface 路径）；目标无 ASC 返回 nullptr。 */
	class UAbilitySystemComponent* GetCurrentTargetASC() const;

private:
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> CurrentTarget;
};
