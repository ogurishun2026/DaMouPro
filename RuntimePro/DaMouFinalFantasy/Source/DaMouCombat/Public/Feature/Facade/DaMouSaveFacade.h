// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Feature/Facade/DaMouFacadeBase.h"
#include "DaMouSaveFacade.generated.h"

class AActor;
class UDaMouAttributeSet;

/**
 * 单个 Character 的存档快照（ADR-0014 §Negative）。
 *
 * 为什么需要 snapshot 而非"直接序列化 ASC"：
 *   - UAbilitySystemComponent 持有 Ability/GE/Cooldown 等运行时 spec，
 *     无法稳定序列化（class ptr / handle / spec 数据全是引用）
 *   - GetLifetimeReplicatedProps 是 Replication 配置，不是存档配置
 *   - 设计原则：存档 = "可恢复的语义最小集"，不持运行时复杂结构
 *
 * 当前覆盖：核心数值（Health / MaxHealth / AttackPower / Defense /
 *           CritRate / CritMultiplier）。
 * 未来扩展：装备 ID 列表（DataAsset 指针存 FName）/ 已学技能 ID（FGameplayTag）
 *           / Buff 列表（USaveSlot 自己拓展）。
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouCharacterSaveSnapshot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float Health = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float AttackPower = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float Defense = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float CritRate = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "DaMou|Save|Character")
	float CritMultiplier = 1.5f;
};

/**
 * Save Facade（ADR-0012 §8 + ADR-0014 §Negative）— 存档系统对外入口。
 *
 * 当前职责（最小落地）：
 *   - 提供 Capture/Restore Character snapshot API（in-memory，不写盘）
 *   - 让上层（ChapterFacade / 自动存档点）能在 Completed → Idle 边触发存档逻辑
 *
 * 不在本轮做（明确范围）：
 *   - 实际写盘（USaveGame / IFileManager）— 等 SaveSlot 系统设计完
 *   - 加密 / 校验（防作弊）— ADR-保密相关
 *   - 跨平台 / 云存档 — ADR 未确定
 *   - 章节进度 / 解锁项 / 库存（ChapterFacade / ProgressionFacade 自己拓展接口）
 *
 * 模块归属：DaMouCombat（直接接触 UDaMouAttributeSet 类型，无法放 Core）。
 * 当 Save 需要跨 Combat / World / Progression 多域时，再考虑抽 Core 通用接口。
 */
UCLASS(BlueprintType)
class DAMOUCOMBAT_API UDaMouSaveFacade : public UDaMouFacadeBase
{
	GENERATED_BODY()

public:
	virtual void Initialize() override;
	virtual void Shutdown() override;
	virtual FName GetFacadeName() const override { return TEXT("Save"); }

	/**
	 * 从 Character 抓取 snapshot。Character 必须实现 IAbilitySystemInterface
	 * 且持有 UDaMouAttributeSet；任一缺失返回 false。
	 *
	 * **失败语义**：返回 false 时 OutSnapshot 会被**重置为默认值**（Health=100/MaxHealth=100/...），
	 * 不保留调用方传入的旧值。这是有意设计：让"没读到 = 给个安全默认"，
	 * 但调用方仍应通过返回值判断成败，避免 silent 拿到默认 snapshot 后误以为是真数据。
	 *
	 * 不修改 Character 本身。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Save")
	bool CaptureCharacterSnapshot(const AActor* TargetActor, FDaMouCharacterSaveSnapshot& OutSnapshot) const;

	/**
	 * 把 snapshot 写回 Character.AttributeSet。
	 * 走 SetNumericAttributeBase 触发 PreAttributeChange clamp（确保数值合法）。
	 *
	 * 返回 false：Target 无 ASC / 无 AttributeSet。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Save")
	bool RestoreCharacterSnapshot(AActor* TargetActor, const FDaMouCharacterSaveSnapshot& Snapshot);
};
