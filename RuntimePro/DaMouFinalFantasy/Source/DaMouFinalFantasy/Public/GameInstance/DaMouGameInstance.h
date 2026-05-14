// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "DaMouGameInstance.generated.h"

/**
 * 项目主 GameInstance。跨 World 持久（PIE / 切关卡都同一实例）。
 *
 * 职责：
 *   - 承载 GameInstanceSubsystem（SaveSystem / TimeSystem / 全局事件总线等）
 *   - 提供项目级初始化/关闭钩子
 *
 * 注意此类**故意保持最小**：不直接管理状态，只是 Subsystem 宿主。
 * 状态管理通过派生 UGameInstanceSubsystem 实现（见 UDaMouCoreSubsystem 范例）。
 *
 * 配置：DefaultEngine.ini 的 [/Script/EngineSettings.GameMapsSettings]
 *   GameInstanceClass=/Script/DaMouFinalFantasy.DaMouGameInstance
 */
UCLASS()
class DAMOUFINALFANTASY_API UDaMouGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;
	virtual void Shutdown() override;
};
