// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/**
 * DaMouWorld module — Chapter / Time / Climate / World Partition 集成（ADR-0011）。
 *
 * Foundation/  纯函数 / 数据结构（章节定义、地图查询等）
 * Core/        ChapterStateMachine、TimeSystem、ClimateSystem
 * Feature/     ChapterFacade 实现层
 *
 * 依赖：DaMouCore；不允许反向被 DaMouCore include。
 * 不依赖 DaMouCombat（章节内战斗逻辑由 Combat 自己管，World 只负责章节生命周期）。
 */
class FDaMouWorldModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
