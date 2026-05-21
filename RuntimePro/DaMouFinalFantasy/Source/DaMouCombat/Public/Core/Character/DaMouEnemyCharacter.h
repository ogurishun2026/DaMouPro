// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "DaMouEnemyCharacter.generated.h"

/**
 * 敌人 Character — 本轮空壳占位。
 *
 * 当前职责：继承 ADaMouCharacterBase 拿到 ASC + AttributeSet，作为 ApplyDamage
 * 的目标载体（DamageExecution 测试 harness 用）。
 *
 * 未来落地：BT/AIController 绑定、感知组件、AI 行为派发。本轮均不实现。
 */
UCLASS()
class DAMOUCOMBAT_API ADaMouEnemyCharacter : public ADaMouCharacterBase
{
	GENERATED_BODY()
};
