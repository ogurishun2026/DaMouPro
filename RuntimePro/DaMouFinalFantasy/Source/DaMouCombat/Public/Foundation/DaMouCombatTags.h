// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"

/**
 * DaMouCombat 模块的 GameplayTag 集中表（ADR-0014 §5）。
 *
 * 本轮只声明 GE Execution 当前实际使用到的 tag。其余命名空间（State.* /
 * Ability.* / Status.*）等到首个使用方落地时再加，避免 Project Settings
 * 里裸奔一堆未引用 tag。
 *
 * 跨模块全局 tag 表（DaMouCore/Public/Foundation/DaMouGameplayTags.h）
 * 等到第一个非 Combat 模块需要 tag 时再迁。
 */
namespace DaMouCombatTags
{
	/**
	 * Damage.Base — 由 UDaMouAbility_Attack 通过 SetByCaller 写入，
	 * UDaMouDamageExecution 读出后作为伤害公式的 AttackPower 入参。
	 */
	DAMOUCOMBAT_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Damage_Base);
}
