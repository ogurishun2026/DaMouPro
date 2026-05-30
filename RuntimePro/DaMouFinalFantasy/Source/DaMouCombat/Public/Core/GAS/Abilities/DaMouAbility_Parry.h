// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "DaMouAbility_Parry.generated.h"

class UAbilitySystemComponent;
class UGameplayEffect;
class UDaMouParryComponent;
struct FGameplayEventData;

/**
 * 弹反 Ability 基类（ADR-0014 §3 + ADR-0003 + ADR-0007 §弹反伤害）。
 *
 * 流程（Activate）：
 *   1. CommitAbility — Cost/Cooldown 检查（本轮不开）
 *   2. 查 OwnerActor 上的 UDaMouParryComponent
 *   3. 调 Component->EvaluateParry(NowSec, NowSec) 判定窗口
 *   4. 窗口内 → 触发 OnParrySuccess + Apply 反击 GE 到目标
 *      （Spec 写 SetByCaller Damage.Base + Damage.ParryMultiplier=2.5）
 *   5. 窗口外 → 触发 OnParryFailed，EndAbility(bWasCancelled=true)
 *
 * 与 _Attack 的区别：
 *   - _Attack 主动触发，目标由 EventData/派生类解析
 *   - _Parry 反应式触发，目标由 ParryComponent.LastAttacker（未来扩展）或
 *     基类暴露 GetCounterAttackTargetASC 重写。本轮简化：Target 由调用方
 *     通过 GameplayEventData 注入（同 _Attack 路径）。
 *
 * 设计权衡：
 *   - 不继承 _Attack：语义不同（反应式 vs 主动），且 _Attack 默认走 Damage.Base
 *     单值，_Parry 需要再注入 Damage.ParryMultiplier，路径不重叠
 *   - 不监听 AnimNotify：Parry 窗口由 ParryComponent.OnParryWindowOpened/Closed
 *     从 AnimNotify 调用方推入（ADR-0003 §Decision），Ability 不直接接 Notify
 *
 * 单机阶段：InstancingPolicy=InstancedPerActor / NetExecutionPolicy=LocalOnly。
 */
UCLASS(Abstract, Blueprintable)
class DAMOUCOMBAT_API UDaMouAbility_Parry : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UDaMouAbility_Parry();

	virtual void ActivateAbility(
		const FGameplayAbilitySpecHandle Handle,
		const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo,
		const FGameplayEventData* TriggerEventData) override;

protected:
	/**
	 * 反击目标 ASC：默认从 EventData->Target 走 IAbilitySystemInterface。
	 * 派生可重写做"最后受击者"等更智能的目标解析。
	 * nullptr 时仍触发 OnParrySuccess（弹反窗口判定独立于反击），但不 Apply GE。
	 */
	virtual UAbilitySystemComponent* GetCounterAttackTargetASC(const FGameplayEventData* TriggerEventData) const;

	/**
	 * 反击 GE class — 派生蓝图绑 GE_Damage_Physical 等资产（与 _Attack 共用同一类）。
	 * GE 必须挂 UDaMouDamageExecution；本基类通过 SetByCaller 注入弹反语义。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Damage")
	TSubclassOf<UGameplayEffect> CounterDamageEffectClass;

	/**
	 * 反击基础伤害 — SetByCaller(Damage.Base) 入参。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Damage", meta = (ClampMin = "0.0"))
	float CounterBaseDamage = 50.f;

	/**
	 * 弹反倍率 — SetByCaller(Damage.ParryMultiplier) 入参，DamageExecution 读取后
	 * 视 > 1.0 即激活弹反分支。ADR-0007 §弹反伤害默认 2.5x，clamp 在纯函数 [1, 8]。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Damage", meta = (ClampMin = "1.0", ClampMax = "8.0"))
	float ParryMultiplier = 2.5f;

	/** 严苛模式：true=要求 ParryComponent 存在 + 窗口内才 Apply GE；false=直接 Apply（debug 用）。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Parry")
	bool bRequireParryWindow = true;

	/**
	 * 弹反成功播放的蒙太奇（占位，可空）。
	 *
	 * 当前阶段：派生蓝图绑 AM_Player_Parry 后异步播放；nullptr 直接跳过。
	 * 仅在 ParryWindow 命中后才播（区别于 Attack 一律播）。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Animation")
	TObjectPtr<class UAnimMontage> ParrySuccessMontage = nullptr;
};
