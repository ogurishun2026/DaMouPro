// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Core/Character/DaMouCharacterBase.h"
#include "DaMouPlayerCharacter.generated.h"

class UInputAction;
class UInputComponent;
class UGameplayAbility;
struct FInputActionValue;

/**
 * 玩家 Character — Game 壳模块。
 *
 * 当前阶段职责：
 *   - 继承 ADaMouCharacterBase 拿 GAS 三件套
 *   - SetupPlayerInputComponent 接 EnhancedInput → Ability 桥接
 *   - 按 AbilityInputBindings 在 InputAction(Started) 时调 ASC->TryActivateAbilityByClass
 *
 * 设计权衡：
 *   - **数据驱动**：IA → Ability 映射用 EditDefaultsOnly TMap，蓝图子类配置；
 *     避免在 C++ 里 hardcode "AttackAction 触发 UDaMouAbility_Attack"，未来加
 *     Parry/Dodge 不用改 C++
 *   - **统一 Started 触发**：所有 Ability 走 ETriggerEvent::Started 入口；
 *     需要 hold/charge 的 Ability 在自己内部用 AbilityTask_WaitInputRelease 处理
 *   - **暂不接 EventData**：当前 UDaMouAbility_Attack 走 GetAttackTargetASC 默认
 *     EventData 路径取目标；输入触发时 EventData 为 nullptr 会导致 cancel —— 这是
 *     正确行为（玩家按键时还没"选目标"，目标解析由派生 Ability 重写 GetAttackTargetASC
 *     做射线/锁定）。本基类 Player 不负责目标解析。
 *
 * 未来落地：Camera/Spring Arm、SaveFacade 钩子、AnimMontage 同步、HUD 数据源。
 */
UCLASS()
class DAMOUFINALFANTASY_API ADaMouPlayerCharacter : public ADaMouCharacterBase
{
	GENERATED_BODY()

public:
	ADaMouPlayerCharacter();

	/**
	 * Input → Ability 路由（暴露给测试 + 蓝图调用，无需通过 EnhancedInput 真按键）：
	 * 在 ASC 上 TryActivateAbilityByClass(InAbilityClass)，找不到 spec 时返回 false。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Input")
	bool TryActivateAbilityFromInput(TSubclassOf<UGameplayAbility> InAbilityClass);

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/**
	 * InputAction → Ability class 映射。蓝图子类配置：
	 *   { IA_Attack: BP_Ability_LightAttack, IA_Parry: BP_Ability_Parry, ... }
	 * SetupPlayerInputComponent 时统一 bind 到 OnAbilityInputTriggered。
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "DaMou|Input")
	TMap<TObjectPtr<UInputAction>, TSubclassOf<UGameplayAbility>> AbilityInputBindings;

private:
	/** EnhancedInput delegate handler：从 InputAction 反查映射 ability，触发激活。 */
	void HandleAbilityInputTriggered(const FInputActionValue& Value, UInputAction* SourceAction);
};
