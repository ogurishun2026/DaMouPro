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
 * 实现策略（audit B-1 修法）：
 *   ApplyDamage **不走 GE / Execution**，直接用 Foundation 层纯函数 Calculate
 *   + ASC.ApplyModToAttribute(IncomingDamage, FinalDamage)：
 *     - 避免 Execution capture Source.CritRate（Facade 无明确 Source，会读到 Target 自身）
 *     - "系统伤害"语义干净：不触发暴击 / 不广播 GameplayCue / 不进 Active GE 列表
 *     - 调用方需要 Cue 表现请自己 ASC->ExecuteGameplayCue，或走 Ability 路径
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
	 * 上层入口：对 Target Actor 施加伤害。
	 *
	 * 流程：
	 *   1. Target 的 ASC 必须存在（IAbilitySystemInterface 派生），否则 return false
	 *   2. 取 Target.AttributeSet 读 Defense（其余暴击属性 Facade 路径不参与）
	 *   3. DaMouDamageCalc::Calculate(Request, [Defense override, Crit=0])
	 *   4. ASC.ApplyModToAttribute(IncomingDamage, FinalDamage)
	 *      → AttributeSet.PostGameplayEffectExecute 接管扣 Health（同 GE 路径）
	 *
	 * 弹反语义保留：Request.bIsParry / ParryMultiplier 透传到纯函数 Calculate。
	 *
	 * 返回：是否成功 Apply（false = Target 无 ASC / 无 AttributeSet / FinalDamage<=0）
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
	/** 取 ASC：通过 IAbilitySystemInterface 转发，封装 const_cast 细节。 */
	static UAbilitySystemComponent* GetASC(const AActor* TargetActor);
};
