// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Combat/AI/DaMouCurrentTargetComponent.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"

UDaMouCurrentTargetComponent::UDaMouCurrentTargetComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDaMouCurrentTargetComponent::SetCurrentTarget(AActor* InTarget)
{
	CurrentTarget = InTarget;
}

AActor* UDaMouCurrentTargetComponent::GetCurrentTarget() const
{
	// WeakPtr.Get() 在目标被销毁时返回 nullptr — 调用方安全。
	return CurrentTarget.Get();
}

UAbilitySystemComponent* UDaMouCurrentTargetComponent::GetCurrentTargetASC() const
{
	AActor* T = GetCurrentTarget();
	if (!T) { return nullptr; }
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(T);
}
