// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "DaMouCoreSubsystem.generated.h"

/**
 * 项目级 GameInstance Subsystem 模板。
 *
 * 用作未来 SaveSubsystem / TimeSubsystem / 全局 EventBus 等的参考实现。
 * 现在只做"我活着"的 sentinel：
 *   - Initialize 打 log
 *   - Deinitialize 打 log
 *   - 提供 bInitialized 状态用于测试
 *
 * 派生新 GameInstanceSubsystem 的标准做法：
 *   1. 继承 UGameInstanceSubsystem（不一定要继承本类，本类只是参考）
 *   2. 覆盖 Initialize / Deinitialize / ShouldCreateSubsystem
 *   3. 注入依赖通过 Collection.InitializeDependency<其它 Subsystem>(...)
 *   4. 用 UE_LOG(LogDaMou<System>, ...) 标识 lifecycle
 *
 * 自动注册：UGameInstanceSubsystem 派生类无需在 .uproject 或 .ini 注册。
 * 引擎在 GameInstance 创建时通过反射自动发现并实例化所有派生类。
 */
UCLASS()
class DAMOUFINALFANTASY_API UDaMouCoreSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category = "DaMou|Core")
	bool IsInitialized() const { return bInitialized; }

private:
	bool bInitialized = false;
};
