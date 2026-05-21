// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "DaMouAbility_Attack.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
struct FGameplayEventData;

/**
 * 普通攻击 Ability 基类（ADR-0014 §3）。
 *
 * 流程（Activate）：
 *   1. CommitAbility — 走 GAS 标准 Cost/Cooldown 检查（本轮不开 Cost/Cooldown
 *      但保留入口，CommitAbility 失败兜底 EndAbility）
 *   2. GetAttackTargetASC(TriggerEventData) 取目标 ASC（默认从 EventData.Target 强转）
 *   3. MakeOutgoingGameplayEffectSpec(DamageEffectClass) → AssignTagSetByCallerMagnitude
 *      (DaMouCombatTags::Damage_Base, BaseDamage)
 *   4. TargetASC->ApplyGameplayEffectSpecToSelf(Spec) — DamageExecution 接管
 *   5. EndAbility(bWasCancelled=false)
 *
 * 派生：单个招式蓝图派生本类配置 BaseDamage / DamageEffectClass / 蒙太奇等
 *      数值/动画/Cue。**绝不在蓝图里写帧判定逻辑**（ADR-0014 §3）。
 *
 * 单机阶段：InstancingPolicy=InstancedPerActor / NetExecutionPolicy=LocalOnly。
 */
UCLASS(Abstract, Blueprintable)
class DAMOUCOMBAT_API UDaMouAbility_Attack : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UDaMouAbility_Attack();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	/**
	 * 取攻击目标 ASC。默认实现从 TriggerEventData->Target 强转。
	 * 派生类可重写以走射线/锁定/AnimNotify-driven 目标解析。
	 * 返回 nullptr 时 Ability 不 Apply 任何 GE，直接 EndAbility。
	 */
	virtual UAbilitySystemComponent* GetAttackTargetASC(const FGameplayEventData* TriggerEventData) const;

	/**
	 * 伤害 GE class — 派生蓝图绑具体 GE_Damage_Physical 等资产。
	 * 该 GE 必须挂 UDaMouDamageExecution 才会真正走伤害计算。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	/**
	 * 本次攻击的 base 伤害值 — Apply 时通过 SetByCaller(Damage.Base) 写入 Spec。
	 * DamageExecution 读取后作为 DaMouDamageCalc::Calculate 的 AttackPower 入参。
	 * （即 Final = BaseDamage × DefenseMultiplier）
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Damage", meta = (ClampMin = "0.0"))
	float BaseDamage = 50.f;

	/**
	 * 攻击动画蒙太奇（占位，可空）。
	 *
	 * 当前阶段：无 SkeletalMesh / AnimBP 资产；本字段允许蓝图派生类绑 Montage，
	 * Activate 时如果非空走 UAbilityTask_PlayMontageAndWait 异步播放，单测路径
	 * Montage 为空直接跳过不影响伤害链路。
	 *
	 * 未来设计层接入：BP_Ability_LightAttack 绑 AM_Player_LightAttack；
	 * Montage 的 AnimNotify 触发判定窗口由 AbilityTask_WaitGameplayEvent 接管
	 * （ADR-0014 §3 "帧判定走 C++ + AnimNotify"）。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Animation")
	TObjectPtr<class UAnimMontage> MontageToPlay = nullptr;
};
