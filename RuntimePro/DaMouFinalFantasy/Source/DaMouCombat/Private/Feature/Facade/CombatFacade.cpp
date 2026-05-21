// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/CombatFacade.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Actor.h"
#include "GameplayEffect.h"

void UCombatFacade::Initialize()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UCombatFacade::Initialize"));
}

void UCombatFacade::Shutdown()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UCombatFacade::Shutdown"));
}

void UCombatFacade::SetDefaultDamageEffectClass(TSubclassOf<UGameplayEffect> InClass)
{
	DefaultDamageEffectClass = InClass;
}

UAbilitySystemComponent* UCombatFacade::GetASC(const AActor* TargetActor)
{
	if (!TargetActor) { return nullptr; }
	// UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent 接受 AActor*（非 const）
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TargetActor));
}

bool UCombatFacade::ApplyDamage(AActor* TargetActor, const FDaMouDamageRequest& Request)
{
	UAbilitySystemComponent* TargetASC = GetASC(TargetActor);
	if (!TargetASC || !DefaultDamageEffectClass)
	{
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("CombatFacade::ApplyDamage skip (TargetASC=%s, DefaultDamageEffectClass=%s)"),
			TargetASC ? TEXT("ok") : TEXT("null"),
			DefaultDamageEffectClass ? TEXT("ok") : TEXT("null"));
		return false;
	}

	if (Request.AttackPower <= 0.f)
	{
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("CombatFacade::ApplyDamage skip — AttackPower=%.1f non-positive"),
			Request.AttackPower);
		return false;
	}

	// 用 Target 自己的 ASC 当 instigator（系统级伤害无 Source）
	FGameplayEffectContextHandle Ctx = TargetASC->MakeEffectContext();
	FGameplayEffectSpecHandle SpecHandle = TargetASC->MakeOutgoingSpec(
		DefaultDamageEffectClass, /*Level=*/1.f, Ctx);
	if (!SpecHandle.IsValid()) { return false; }

	UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
		SpecHandle, DaMouCombatTags::Damage_Base, Request.AttackPower);

	if (Request.bIsParry && Request.ParryMultiplier > 1.f)
	{
		UAbilitySystemBlueprintLibrary::AssignTagSetByCallerMagnitude(
			SpecHandle, DaMouCombatTags::Damage_ParryMultiplier, Request.ParryMultiplier);
	}

	TargetASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	return true;
}

bool UCombatFacade::IsAlive(const AActor* TargetActor) const
{
	const UAbilitySystemComponent* ASC = GetASC(TargetActor);
	if (!ASC) { return false; }

	bool bFound = false;
	const float Hp = ASC->GetGameplayAttributeValue(UDaMouAttributeSet::GetHealthAttribute(), bFound);
	return bFound && Hp > 0.f;
}

float UCombatFacade::GetHealthPct(const AActor* TargetActor) const
{
	const UAbilitySystemComponent* ASC = GetASC(TargetActor);
	if (!ASC) { return 0.f; }

	bool bHpFound = false, bMaxFound = false;
	const float Hp  = ASC->GetGameplayAttributeValue(UDaMouAttributeSet::GetHealthAttribute(),    bHpFound);
	const float Max = ASC->GetGameplayAttributeValue(UDaMouAttributeSet::GetMaxHealthAttribute(), bMaxFound);
	if (!bHpFound || !bMaxFound || Max <= 0.f) { return 0.f; }
	return FMath::Clamp(Hp / Max, 0.f, 1.f);
}
