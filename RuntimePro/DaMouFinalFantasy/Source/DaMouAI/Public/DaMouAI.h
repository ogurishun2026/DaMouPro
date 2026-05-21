// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/**
 * DaMouAI module — Enemy AI / Behavior Tree / Perception（ADR-0011）。
 *
 * Foundation/  纯函数 / 决策算法（评估打分、利用度计算等）
 * Core/        AIController 派生、Perception 配置、Decision base
 * Feature/     具体 Enemy BehaviorTree 节点 / Service / Task
 *
 * 依赖：DaMouCore + DaMouCombat（需要读 AttributeSet / 触发 Ability）。
 * 不允许反向被 Core / Combat include（ADR-0011 §依赖规则）。
 */
class FDaMouAIModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
