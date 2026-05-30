// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DaMouFlipbookConfig.generated.h"

/**
 * 2D 序列帧动画配置（用于 Paper2D Flipbook）。
 * 可在 CSV / DataTable 中配置，也可在蓝图子类中覆盖。
 *
 * 使用方式：
 * 1. 在 UE Editor 运行 Python 脚本 Content/Scripts/create_flipbooks.py
 * 2. 脚本读取 Content/Data/AnimationTable.csv 创建 Flipbook
 * 3. C++ / Blueprint 通过 PaperFlipbookComponent 引用路径播放
 *
 * CSV 列说明：
 *   Name          - Flipbook 名称（不含路径，用于引用）
 *   TexturePath   - 源纹理目录（相对于 /Game/）
 *   FrameCount    - 帧数
 *   FrameDuration - 每帧时长（秒）
 */
USTRUCT(BlueprintType)
struct DAMOUCOMBAT_API FDaMouFlipbookConfig : public FTableRowBase
{
	GENERATED_BODY()

	/** Flipbook 在 Content Browser 中的路径（相对于 /Game/） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
	FString FlipbookPath;

	/** 每帧播放时长（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation", meta=(UIMin="0.01", UIMax="1.0"))
	float FrameDuration = 0.1f;

	/** 是否循环播放 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Animation")
	bool bLoop = true;
};