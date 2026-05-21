// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "DaMouDamageCalc.generated.h"

/**
 * 伤害类型（ADR-0007）。后续 Story-002 暴击 / Story-003 弹反扩展时用。
 */
UENUM(BlueprintType)
enum class EDaMouDamageType : uint8
{
	Physical,
	Parry,
	Critical,
};

/**
 * 伤害请求 — 纯数据，调用方填，伤害计算函数读。
 *
 * 设计原则（ADR-0007）：
 *   - 无状态：所有上下文由调用方传入
 *   - 纯数据：值类型，无 UObject 反射
 *   - 与 GAS 解耦：DamageCalc 不依赖 ASC / GE Spec
 *
 * USTRUCT(BlueprintType)：暴露给 UFUNCTION(BlueprintCallable) 入参，让 Facade
 * 接口能直接传 Request struct（CombatFacade::ApplyDamage 用）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDamageRequest
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	float AttackPower = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	float DefenseStat = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	EDaMouDamageType Type = EDaMouDamageType::Physical;

	/**
	 * 暴击属性（ADR-0007 §暴击系统）。
	 * - CritRate ∈ [0.0, 1.0]：默认 0 即"永不暴击"，旧调用方无破坏
	 * - CritMultiplier ∈ [1.0, 5.0]：默认 1.0 即"暴击=普通伤害"，clamp 在 Calculate 内做
	 *
	 * 当前阶段从 AttributeSet capture，未来支持装备/buff 时仍由调用方注入。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	float CritRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	float CritMultiplier = 1.f;

	/**
	 * 弹反伤害（ADR-0007 §弹反伤害）。
	 * - bIsParry：本次攻击是弹反触发的反击；false 时 ParryMultiplier 不生效
	 * - ParryMultiplier ∈ [1.0, 8.0]：默认 2.5x；clamp 在 Calculate 内做
	 *
	 * 暴击 + 弹反同时触发：CombinedMultiplier = min(CritMul × ParryMul, 8.0)
	 *
	 * 调用方约定：bIsParry 仅在 UDaMouAbility_Parry 反击路径中由 Ability 显式注入
	 * （走 SetByCaller(Parry.Active) 或直接传 Request）；DamageExecution 不 capture。
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	bool  bIsParry = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Damage")
	float ParryMultiplier = 2.5f;
};

/**
 * 伤害结果 — 计算函数返回。携带最终伤害 + 中间量便于审计/HUD 显示。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouDamageResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	float FinalDamage = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	float BaseDamage = 0.f;          // 防御减免后的基础伤害（无暴击/弹反加成）

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	float DefenseMultiplier = 1.f;   // [0.1, 1.0]

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	EDaMouDamageType Type = EDaMouDamageType::Physical;

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	bool bIsCritical = false;

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Damage")
	bool bIsParry = false;
};

/**
 * 纯函数伤害计算（ADR-0007 Foundation 层，无 GAS 依赖）。
 *
 * 当前提供：
 *   - CalculateBaseDamage：防御衰减公式
 *   - CalculateWithCrit：暴击随机化（damage-calc-002）
 *
 * 后续 Story 扩展：
 *   - CalculateParryDamage（Story-003）
 *   - ClampDamageBoundaries（Story-004）
 */
namespace DaMouDamageCalc
{
	/**
	 * 防御衰减公式（ADR-0007 §Decision）：
	 *
	 *   multiplier = 1 - Defense / (Defense + 100)
	 *   multiplier = max(0.1, multiplier)   // 减免上限 90%
	 *   damage = AttackPower * multiplier
	 *
	 * 边界：
	 *   - Defense < 0 视为 0（防御不能负贡献）
	 *   - AttackPower < 0 视为 0
	 *   - Defense 极大值：multiplier 渐近 0，被 clamp 到 0.1
	 *
	 * 验证：
	 *   Def=0    → mul=1.0    → 100% damage
	 *   Def=100  → mul=0.5    → 50% damage
	 *   Def=1000 → mul=0.0909 → clamp 0.1 → 10% damage
	 */
	DAMOUCOMBAT_API float CalculateBaseDamage(float AttackPower, float DefenseStat);

	/** 计算防御乘数（独立暴露便于测试/UI 显示防御百分比） */
	DAMOUCOMBAT_API float CalculateDefenseMultiplier(float DefenseStat);

	/**
	 * RNG 来源：测试可注入确定性序列；运行时默认走 FMath::FRand()。
	 * 返回 [0,1) 的 float。
	 */
	using FRandStream = TFunction<float()>;

	DAMOUCOMBAT_API float DefaultRand();

	/**
	 * 暴击系统（ADR-0007 §暴击系统）：
	 *
	 *   bIsCrit = Rand() < clamp(CritRate, 0, 1)
	 *   Multiplier = bIsCrit ? clamp(CritMultiplier, 1, 5) : 1.0
	 *
	 * 输入 BaseDamage 已经过防御衰减；输出 FinalDamage = BaseDamage × Multiplier。
	 * RNG 由调用方注入（默认 DefaultRand），让单测可走确定性路径。
	 */
	struct FCritResult
	{
		float FinalDamage = 0.f;
		bool  bIsCritical = false;
		float AppliedMultiplier = 1.f;  // 实际生效的暴击倍率（未暴击时 = 1.0）
	};

	DAMOUCOMBAT_API FCritResult CalculateWithCrit(
		float BaseDamage,
		float CritRate,
		float CritMultiplier,
		const FRandStream& Rand = FRandStream());

	/**
	 * Combined Multiplier（ADR-0007 §Combined Multiplier）。
	 *
	 *   CritFactor  = bIsCrit  ? clamp(CritMultiplier,  1, 5) : 1.0
	 *   ParryFactor = bIsParry ? clamp(ParryMultiplier, 1, 8) : 1.0
	 *   Combined    = min(CritFactor × ParryFactor, 8.0)   // 硬上限
	 *
	 * 暴击 + 弹反同时触发时叠加，但最终封顶 8.0x（防御性，避免装备/buff 链
	 * 失控让伤害爆炸）。
	 */
	static constexpr float CombinedMultiplierCap = 8.f;

	DAMOUCOMBAT_API float CalculateCombinedMultiplier(
		bool  bIsCritical,
		float CritMultiplier,
		bool  bIsParry,
		float ParryMultiplier);

	/**
	 * struct 形式：业务侧用 FDaMouDamageRequest → FDaMouDamageResult。
	 *
	 * 内部流程：CalculateBaseDamage(防御衰减) → CalculateWithCrit(暴击 RNG) →
	 *   叠加 ParryMultiplier 走 CalculateCombinedMultiplier(...) cap 8.0 →
	 *   写回 Result.FinalDamage / BaseDamage / DefenseMultiplier / bIsCritical / bIsParry。
	 *
	 * Rand 默认 nullptr 走 FMath::FRand；测试可注入 lambda 控制暴击触发。
	 */
	DAMOUCOMBAT_API FDaMouDamageResult Calculate(
		const FDaMouDamageRequest& Request,
		const FRandStream& Rand = FRandStream());
}
