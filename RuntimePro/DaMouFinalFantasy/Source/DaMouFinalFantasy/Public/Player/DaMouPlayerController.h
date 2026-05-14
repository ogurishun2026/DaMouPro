// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DaMouPlayerController.generated.h"

class UDaMouInputConfig;
class UDaMouInputSubsystem;

/**
 * 项目主 PlayerController。
 * 职责（Story-001 范围）：
 *   - BeginPlay 时把 DefaultInputConfig 注入到 UDaMouInputSubsystem
 *   - 覆写 InputKey 把原始按键转发给 Subsystem 做设备切换检测
 *
 * 动作绑定（Attack/Parry/Dodge 等）不在此类处理 —— 由 Story-002 和后续 story 分派给
 * 对应的 Actor/Component（角色、菜单、对话 UI）。这里只做"输入框架接入"。
 */
UCLASS()
class DAMOUFINALFANTASY_API ADaMouPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADaMouPlayerController();

	/**
	 * 默认输入配置。可在蓝图子类或 Project Settings（DefaultGame.ini
	 * 的 PlayerControllerClass）里指向 DA_DaMouInputConfig 资产。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Input")
	TSoftObjectPtr<UDaMouInputConfig> DefaultInputConfig;

protected:
	virtual void BeginPlay() override;
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;

private:
	UDaMouInputSubsystem* GetInputSubsystem() const;
};
