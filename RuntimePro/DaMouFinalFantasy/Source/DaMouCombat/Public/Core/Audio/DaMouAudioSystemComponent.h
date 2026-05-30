// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DaMouAudioSystemComponent.generated.h"

/**
 * 音效系统组件（combat-parry-system Story-006）。
 *
 * 职责：
 *   - 异步播放弹反音效（≤16ms 延迟）
 *   - 提供 Counter 专属音效接口
 *   - 管理音乐静音（淡出 1500ms）
 *
 * 设计决策（ADR-0004 Audio Middleware）：
 *   - 所有音效调用异步执行，不阻塞游戏线程
 *   - 使用 Audio Component 的 fade 功能实现音乐静音
 *   - 当前为占位实现，真实音效资产到位后替换路径
 *
 * 接口：
 *   - PlayParrySuccessSound() — 普通弹反成功，清脆金属撞击声
 *   - PlayParryCounterSound() — Counter 触发，专属音效
 *   - PlayParryFailedSound() — 弹反失败，沉闷打击声
 *   - FadeOutMusic(DurationSec) — 音乐淡出
 */
UCLASS(ClassGroup = (DaMou), meta = (BlueprintSpawnableComponent))
class DAMOUCOMBAT_API UDaMouAudioSystemComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDaMouAudioSystemComponent();

protected:
	virtual void BeginPlay() override;

public:
	/**
	 * 播放普通弹反成功音效。
	 * 清脆金属撞击声，异步播放不阻塞。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Audio")
	void PlayParrySuccessSound();

	/**
	 * 播放 Counter 触发专属音效。
	 * 比普通弹反更响亮，有特殊泛音。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Audio")
	void PlayParryCounterSound();

	/**
	 * 播放弹反失败音效。
	 * 沉闷打击声。
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Audio")
	void PlayParryFailedSound();

	/**
	 * 音乐淡出（静音）。
	 * @param DurationSec 淡出时长（秒），默认 1.5s
	 */
	UFUNCTION(BlueprintCallable, Category = "DaMou|Audio")
	void FadeOutMusic(float DurationSec = 1.5f);

	/**
	 * 获取上次播放时间戳（用于延迟验证）。
	 */
	float GetLastSoundPlayTime() const { return LastSoundPlayTime; }

private:
	/** 上次播放音效时间戳（用于延迟验证） */
	float LastSoundPlayTime = 0.f;
};
