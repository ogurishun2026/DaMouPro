// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/**
 * DaMouCombat module — GAS 战斗主干（ADR-0014）。
 *
 * Foundation/  纯函数 DamageCalc（ADR-0007）
 * Core/GAS/    AttributeSet / Ability / GameplayEffect / Execution
 * Core/Stance/ 架势系统（ADR-0009）
 * Feature/     CombatFacade 实现层、Parry 业务逻辑
 *
 * 依赖：DaMouCore；不允许反向被 DaMouCore include。
 */
class FDaMouCombatModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
