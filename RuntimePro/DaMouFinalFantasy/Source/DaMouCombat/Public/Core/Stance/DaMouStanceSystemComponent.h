// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DaMouStanceSystemComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FDaMouStanceStateChanged, EDaMouStanceState, NewState);
/** Counter 触发广播（通知伤害计算系统应用×1.5 加成） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FDaMouCounterTriggeredSignature);
/** 架势值变化广播（通知 UI 更新架势条显示） */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FDaMouStanceValueChanged, float, NewValue, float, Change);

/**
 * 架势状态枚举。
 * High (70-100): 攻势，利于进攻
 * Mid  (30-69):  均衡
 * Low  (0-29):   守势，利于防守
 */
UENUM(BlueprintType)
enum class EDaMouStanceState : uint8
{
	High   UMETA(DisplayName = "攻势（高）"),
	Mid    UMETA(DisplayName = "均衡（中）"),
	Low    UMETA(DisplayName = "守势（低）")
};

/**
 * 架势系统组件（ADR-0009 §Stance System）。
 *
 * 职责：
 *   - 持架势条 Value（0-100），自动 clamp
 *   - 根据 Value 计算架势状态 EStanceState（High/Mid/Low）
 *   - ApplyStanceChange() 应用变化，自动状态切换并广播
 *   - 架势恢复逻辑由 Tick 或外部调用者驱动
 *
 * Counter 条件（ADR-0009 §Counter Trigger）：
 *   玩家架势 >= 70 且 敌人架势 <= 30
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouStanceSystemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouStanceSystemComponent();

	/**
	 * 应用架势变化。
	 * 自动 clamp 到 [0, 100]，状态变化时广播 OnStanceStateChanged。
	 *
	 * @param Change 架势变化量（正值增加，负值减少）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void ApplyStanceChange(float Change);

	/**
	 * 强制设置架势值（不常用，用于同步/测试）。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void SetStanceValue(float NewValue);

	/**
	 * 检查 Counter 条件是否满足。
	 * 条件：自己架势 >= 70 且 对方架势 <= 30
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	bool IsCounterPossible(float EnemyStance) const;

	/** 获取当前架势值 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	float GetStanceValue() const { return Value; }

	/** 获取当前架势状态 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	EDaMouStanceState GetStanceState() const { return State; }

	/** 获取架势状态显示名称（用于 UI） */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	FText GetStanceStateDisplayName() const;

	/**
	 * 设置战斗状态（影响恢复倍率：脱战×3.0）。
	 * 典型调用：AI Controller 检测到敌人 → SetInCombat(true)，脱离战斗 → SetInCombat(false)
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void SetInCombat(bool bInCombat);

	/** 获取当前是否为战斗状态 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	bool IsInCombat() const { return bIsInCombat; }

	/**
	 * 设置硬直状态（硬直期间不恢复架势）。
	 * 典型调用：受击时 GameplayAbility 或动画 Notify 调用 SetStunned(true)。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void SetStunned(bool bStunned);

	/** 获取当前是否处于硬直状态 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	bool IsStunned() const { return bIsStunned; }

	/**
	 * 弹反成功处理（Story-003 Counter Trigger）。
	 * 根据架势条件判断是否触发 Counter：
	 *   - Counter 条件满足（自己架势>=70 且 敌人架势<=30）：架势+25，广播 OnCounterTriggered
	 *   - 普通弹反成功：架势+15
	 *
	 * @param EnemyStance 敌人当前架势值（用于 Counter 条件判定）
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void OnParrySuccess(float EnemyStance);

	/**
	 * 弹反失败处理（Story-003）。
	 * 架势-10（ADR-0009 §Parry Failed）。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Stance")
	void OnParryFailed();

	/**
	 * 获取架势伤害修正系数（Story-004）。
	 * High=1.20（攻势+20%），Mid=1.00（均衡），Low=0.90（守势-10%）。
	 * 供伤害计算系统调用。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	float GetStanceDamageModifier() const;

	/**
	 * 计算最终伤害（Story-004）。
	 * BaseDamage × GetStanceDamageModifier()。
	 */
	UFUNCTION(BlueprintPure, Category = "DaMou|Stance")
	float GetFinalDamage(float BaseDamage) const;

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	/** 架势值变化时广播（参数：新状态） */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Stance")
	FDaMouStanceStateChanged OnStanceStateChanged;

	/**
	 * Counter 触发时广播。
	 * 通知伤害计算系统应用弹反伤害×1.5 加成。
	 * 由 OnParrySuccess 在 Counter 条件满足时触发。
	 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Stance")
	FDaMouCounterTriggeredSignature OnCounterTriggered;

	/**
	 * 架势值变化时广播（参数：新值，变化量）。
	 * 通知 UI 更新架势条显示。
	 */
	UPROPERTY(BlueprintAssignable, Category = "DaMou|Stance")
	FDaMouStanceValueChanged OnStanceValueChanged;

protected:
	/** 当前架势值（0-100） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Stance", meta = (UIMin = "0", UIMax = "100"))
	float Value = 50.f;

	/** 当前架势状态 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Stance")
	EDaMouStanceState State = EDaMouStanceState::Mid;

public:
	/** 默认架势恢复速度（2.0/sec，ADR-0009 §Recovery） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Stance", meta = (ClampMin = "0"))
	float RecoveryRate = 2.f;

	/** 架势恢复倍率（受状态影响：High=0.5, Mid=1.0, Low=1.5） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "DaMou|Stance")
	float RecoveryMultiplier = 1.f;

	/** 脱战恢复倍率（×3.0，ADR-0009 §Recovery） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Stance", meta = (ClampMin = "0"))
	float OutOfCombatRecoveryMultiplier = 3.f;

private:
	/** 是否处于战斗状态 */
	UPROPERTY()
	bool bIsInCombat = false;

	/** 是否处于硬直状态（硬直期间不恢复架势） */
	UPROPERTY()
	bool bIsStunned = false;

	/** 根据架势值计算状态 */
	EDaMouStanceState CalculateState(float StanceValue) const;
};
