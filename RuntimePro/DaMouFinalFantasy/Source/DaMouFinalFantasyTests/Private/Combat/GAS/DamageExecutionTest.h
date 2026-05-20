// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "DamageExecutionTest.generated.h"

/**
 * 测试-only GE class：CDO 在构造时挂上 UDaMouDamageExecution。
 * 走 GAS 标准 MakeOutgoingSpec(class) 路径，而不是 NewObject<UGameplayEffect>。
 *
 * 不放进 DaMouCombat：这是测试 fixture，不是 runtime 内容。
 * 真实 GE_Damage_Physical 资产将来用蓝图配置。
 */
UCLASS()
class UDaMouTestDamageGE : public UGameplayEffect
{
	GENERATED_BODY()

public:
	UDaMouTestDamageGE();
};
