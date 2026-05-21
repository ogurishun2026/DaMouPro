// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

/**
 * DaMouCombat 模块的 GameplayTag 集中表。
 *
 * **与 ADR-0014 §5 的偏差（已对齐）**：ADR §5 文字最初规划集中在
 * `DaMouCore/Public/Foundation/DaMouGameplayTags.h`。当前阶段所有使用方
 * 都在 Combat 模块（Damage.Base 由 DaMouAbility_Attack 写入、
 * DaMouDamageExecution 读取），先做 Combat 本地化以避免 Core 反向被
 * 不存在的下游引用。
 *
 * **迁移触发条件**：当首个非 Combat 模块（UI/Narrative/AI/World）需要
 * 引用 GameplayTag 时，把本表整体平迁到 DaMouCore，并同步更新 ADR-0014 §5。
 *
 * 本轮只声明 GE Execution 当前实际使用到的 tag。其余命名空间（State.* /
 * Ability.* / Status.*）等到首个使用方落地时再加，避免 Project Settings
 * 里裸奔一堆未引用 tag。
 */
namespace DaMouCombatTags
{
	/**
	 * Damage.Base — 由 UDaMouAbility_Attack 通过 SetByCaller 写入，
	 * UDaMouDamageExecution 读出后作为伤害公式的 AttackPower 入参。
	 */
	DAMOUCOMBAT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Base);

	/**
	 * Damage.ParryMultiplier — UDaMouAbility_Parry 反击路径通过 SetByCaller 写入
	 * 本次弹反的 ParryMultiplier 值（默认 2.5）。
	 *
	 * DamageExecution 读取后：值 > 1.0 即视为弹反生效（bIsParry=true），
	 * 走 DaMouDamageCalc::CalculateCombinedMultiplier 的弹反分支；
	 * 值缺失或 ≤ 1.0 视为普通攻击。
	 *
	 * 不引入额外 IsParry 布尔 tag：单一数值入口表达"是否弹反 + 倍率多少"两件事。
	 */
	DAMOUCOMBAT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_ParryMultiplier);

	/**
	 * GameplayCue.Damage.Hit — 受击表现（粒子/音效/相机抖动）触发点。
	 * 当前阶段无 Cue 蓝图资产；ASC->ExecuteGameplayCue 走全局 Cue handler
	 * 路径（UDaMouCombatCueHandler），未来美术资产到位后直接挂蓝图 Cue Notify。
	 */
	DAMOUCOMBAT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(GameplayCue_Damage_Hit);
}
