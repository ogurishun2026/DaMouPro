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
 *   AttackPower               — 攻击力（保留为成长属性入口；GE 公式经 SetByCaller 注入）
 *   Defense                   — 防御力（伤害公式输入，ADR-0007）
 *   CritRate                  — 暴击率 [0, 1]（damage-calc-002 / ADR-0007 §暴击系统）
 *   CritMultiplier            — 暴击倍率 [1, 5]（同上）
 *   IncomingDamage (Meta)     — Execution 写入的临时载体；PostExecute 转 Health 扣减后清零，不 replicate
 *
 * 服务器单机阶段所有"真实"属性 COND_None replicate（实际不联机，配置先到位避免后期返工）。
 * Meta Attribute (IncomingDamage) 不进 GetLifetimeReplicatedProps，仅服务器侧 Execution 流程内有效。
 *
 * PreAttributeChange：Health clamp [0, MaxHealth]；Max/AttackPower/Defense 非负 clamp；
 *                     CritRate clamp [0, 1]；CritMultiplier clamp [1, 5]。
 * PostGameplayEffectExecute：IncomingDamage → Health 扣减 + 清零（ADR-0014 §7 协作 boundary）。
 *
 * 后续 ADR-002x 会再加 Stamina/StanceGauge。
 */
UCLASS()
class DAMOUCOMBAT_API UDaMouAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UDaMouAttributeSet();

	//~ UAttributeSet
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostGameplayEffectExecute(const struct FGameplayEffectModCallbackData& Data) override;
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

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_CritRate)
	FGameplayAttributeData CritRate;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, CritRate)

	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes", ReplicatedUsing = OnRep_CritMultiplier)
	FGameplayAttributeData CritMultiplier;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, CritMultiplier)

	/**
	 * Meta Attribute（ADR-0014 §7）：Execution 输出的临时伤害载体。
	 * - 不 replicate（服务器侧 Execution 流程内瞬态有效）
	 * - GE Execution 通过 AddOutputModifier(Additive) 写入
	 * - PostGameplayEffectExecute 读出后立即清零，转换为 Health 扣减
	 */
	UPROPERTY(BlueprintReadOnly, Category = "DaMou|Attributes|Meta")
	FGameplayAttributeData IncomingDamage;
	ATTRIBUTE_ACCESSORS(UDaMouAttributeSet, IncomingDamage)

protected:
	UFUNCTION()
	virtual void OnRep_Health(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_MaxHealth(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_AttackPower(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_Defense(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_CritRate(const FGameplayAttributeData& Old);

	UFUNCTION()
	virtual void OnRep_CritMultiplier(const FGameplayAttributeData& Old);
};
