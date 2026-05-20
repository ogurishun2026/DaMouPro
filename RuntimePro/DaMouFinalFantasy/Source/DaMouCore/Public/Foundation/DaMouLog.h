// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

/**
 * 项目级日志 category 总目录。
 *
 * 命名规则：
 *   - 项目前缀：LogDaMou
 *   - 子系统：LogDaMou + <System>  (例：LogDaMouInput)
 *   - 工具/通用：LogDaMou（不带后缀）当 catch-all
 *
 * 用法：
 *   #include "Foundation/DaMouLog.h"
 *   UE_LOG(LogDaMouCombat, Log, TEXT("Parry window opened"));
 *
 * 添加新 category 时：
 *   1. 在本文件 DECLARE_LOG_CATEGORY_EXTERN 一条
 *   2. 在 DaMouLog.cpp 对应 DEFINE_LOG_CATEGORY 一条
 *   3. 不要在子系统的 .cpp 里再用 DEFINE_LOG_CATEGORY_STATIC（旧 LogDaMouInput 用过，
 *      新增不要这样写——分散 + 无法在别处 UE_LOG 它）
 */

// 通用 / 工具
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMou,         Log, All);

// Foundation 层
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouInput,    Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouSave,     Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouAudio,    Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouDamage,   Log, All);

// Core 层
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouMovement, Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouStance,   Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouState,    Log, All);

// Feature 层
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouCombat,   Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouAI,       Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouDialogue, Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouTime,     Log, All);
DAMOUCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogDaMouFacade,   Log, All);
