// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleInterface.h"

/**
 * DaMouCore module — Foundation/Core/Feature 三层。
 *
 * 职责（ADR-0011）：
 *   - Foundation：Log / Math / 纯工具
 *   - Core：Input / Save / Audio / StateMachine 内核
 *   - Feature：Facade 实现（GameAppFacade / SaveFacade 等）
 *
 * 不允许反向依赖 Combat/World/UI/Narrative/AI。
 */
class FDaMouCoreModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
