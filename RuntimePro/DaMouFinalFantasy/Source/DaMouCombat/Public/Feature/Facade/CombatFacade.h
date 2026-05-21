// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Feature/Facade/DaMouFacadeBase.h"
#include "Foundation/DaMouDamageCalc.h"
#include "CombatFacade.generated.h"

class AActor;
class UAbilitySystemComponent;
class UGameplayEffect;

/**
 * Combat Facade（ADR-0012 §8 + ADR-0014 §8）— 战斗系统的应用层入口。
 *
 * 职责：把 GAS 的 ASC / GE Spec / SetByCaller 等细节封装在内，让 UI / AI /
 * Narrative 只通过本 Facade 触发战斗效果。
 *
 * 调用方约定：
 *   - 上层（UI/AI/Narrative）不直接接触 UAbilitySystemComponent / UGameplayEffect
 *   - 通过 ApplyDamage / IsAlive / GetHealthPct 等高层 API 操作
 *   - 不持有领域业务状态（AttributeSet 在 Character；战斗实例数据在 Ability/GE）
 *
 * 模块归属：
 *   - 基类 UDaMouFacadeBase 在 DaMouCore（ADR-0012）
 *   - 本类放 DaMouCombat（ADR-0011 + ADR-0014 §8 实际做法）：依赖 GAS 头文件
 *     不能反向进 Core。Game 壳模块 DaMouFinalFantasy 持有 Facade 实例
 *
 * 不在本类做：
 *   - AI 战斗决策（归 DaMouAI）
 *   - UI 数据绑定（UI 通过 Facade 查询，但 Slate widget 在 DaMouUI）
 *   - 章节/存档相关战斗 hook（归 ChapterFacade / SaveFacade）
 */
UCLASS(BlueprintType)
class DAMOUCOMBAT_API UCombatFacade : public UDaMouFacadeBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual FName GetFacadeName() const override { return TEXT("Combat"); }

	/**
	 * 默认伤害 GE class — Initialize 阶段或运行时由 Game 壳/系统注入；
	 * ApplyDamage 走这个 GE Spec 路径触发 DamageExecution。
	 *
	 * 暴露 setter 让 GameInstance 在 Init 时绑定（规避 default-class 配置侵入 Core）。
	 */
	void SetDefaultDamageEffectClass(TSubclassOf<UGameplayEffect> InClass);

	/**
	 * 上层入口：对 Target Actor 施加伤害。
	 *
	 * 流程：
	 *   1. Target 的 ASC 必须存在（IAbilitySystemInterface 派生），否则 return false
	 *   2. 用 DefaultDamageEffectClass 构造 OutgoingSpec
	 *   3. 通过 SetByCaller(Damage.Base) 注入 Request.AttackPower
	 *   4. 若 Request.bIsParry 则同时注入 Damage.ParryMultiplier
	 *   5. ApplyEffectSpecToSelf
	 *
	 * 不走 Source.AttributeSet 的 CritRate / CritMultiplier capture —— 那是
	 * Ability 触发路径的语义；Facade 层是"系统直接打伤害"（如脚本伤害、环境伤害、
	 * 调试 cheat），暴击属性不参与。如需暴击效果，调用方应通过 Ability 路径。
	 *
	 * 返回：是否成功 Apply（false = Target 无 ASC 或 GE class 未配置）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Combat")
	bool ApplyDamage(AActor* TargetActor, const FDaMouDamageRequest& Request);

	/** Target 是否仍存活（Health > 0） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Combat")
	bool IsAlive(const AActor* TargetActor) const;

	/** Target 当前血量百分比 [0, 1]；TargetActor=null 或无 ASC 返回 0 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Combat")
	float GetHealthPct(const AActor* TargetActor) const;

private:
	/** 默认 Damage GE class — Initialize 时注入或留空。 */
	UPROPERTY()
	TSubclassOf<UGameplayEffect> DefaultDamageEffectClass;

	/** 取 ASC：通过 IAbilitySystemInterface 转发，封装 const_cast 细节。 */
	static UAbilitySystemComponent* GetASC(const AActor* TargetActor);
};
