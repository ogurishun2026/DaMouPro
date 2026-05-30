// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/GAS/Abilities/DaMouAbility_EnemyAttack.h"
#include "Core/Combat/AI/DaMouCurrentTargetComponent.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"

UDaMouAbility_EnemyAttack::UDaMouAbility_EnemyAttack()
{
	// 继承父类 InstancingPolicy/NetExecutionPolicy；这里不需要 override。
}

UAbilitySystemComponent* UDaMouAbility_EnemyAttack::GetAttackTargetASC(const FGameplayEventData* /*TriggerEventData*/) const
{
	// 不读 EventData：AI 触发时 EventData 通常为 null（AIController->TryActivateAbilityByClass）
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	if (!Avatar) { return nullptr; }

	UDaMouCurrentTargetComponent* TargetComp = Avatar->FindComponentByClass<UDaMouCurrentTargetComponent>();
	return TargetComp ? TargetComp->GetCurrentTargetASC() : nullptr;
}
