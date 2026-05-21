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
}
