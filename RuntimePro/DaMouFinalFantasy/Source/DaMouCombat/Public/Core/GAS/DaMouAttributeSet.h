// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "DaMouAttributeSet.generated.h"

/**
 * ATTRIBUTE_ACCESSORS：UE GAS 标准宏，自动生成 GetXAttribute / GetX / SetX / InitX
 * 四个 accessor。等价于：
 *   static FGameplayAttribute Get<Name>Attribute();
 *   float Get<Name>() const;
 *   void  Set<Name>(float NewVal);
 *   void  Init<Name>(float NewVal);
 */
#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

/**
 * 项目主 AttributeSet（ADR-0014）。
 *
 * 一个总表，覆盖角色（玩家 + 敌人）的核心战斗属性。
 *
 * 字段：
 *   Health / MaxHealth        — 当前/最大血量
 *   AttackPower               — 攻击力（伤害公式输入，ADR-0007）
 *   Defense                   — 防御力（伤害公式输入，ADR-0007）
 *
 * 服务器单机阶段所有属性 COND_None replicate（实际不联机，配置先到位避免后期返工）。
 *
 * PreAttributeChange：Health clamp 到 [0, MaxHealth]。
 * 后续 ADR-002x 会再加 Stamina/StanceGauge/CritRate/CritMultiplier/IncomingDamage(Meta)。
 */
UCLASS()
class DAMOUCOMBAT_API UDaMouAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UDaMouAttributeSet();

	//~ UAttributeSet
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	//~ End UAttributeSet

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_Health)
	FGameplayAttributeData Health;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, Health)

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_MaxHealth)
	FGameplayAttributeData MaxHealth;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, MaxHealth)

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_AttackPower)
	FGameplayAttributeData AttackPower;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, AttackPower)

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_Defense)
	FGameplayAttributeData Defense;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, Defense)

protected:
	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_AttackPower(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_Defense(const FGameplayAttributeData& Old);
};
