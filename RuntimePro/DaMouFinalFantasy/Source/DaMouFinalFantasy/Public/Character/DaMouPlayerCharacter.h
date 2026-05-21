// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "DaMouPlayerCharacter.generated.h"

/**
 * 玩家 Character — 本轮空壳占位（放 Game 壳模块）。
 *
 * 放 DaMouFinalFantasy 而非 DaMouCombat 的理由（ADR-0011 依赖规则）：
 * 未来要绑 EnhancedInput / 联调 SaveSubsystem / 触发 HUD，这些模块都不在
 * Combat 允许的下游里；放 Game 壳天然合法。
 *
 * 当前职责：继承 ADaMouCharacterBase 拿 GAS 三件套。
 *
 * 未来落地：EnhancedInput → Ability InputID 绑定、Camera/Spring Arm、
 * SaveFacade 钩子。本轮均不实现。
 */
UCLASS()
class DAMOUFINALFANTASY_API ADaMouPlayerCharacter : public ADaMouCharacterBase
{
	GENERATED_BODY()
};
