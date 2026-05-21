// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/DaMouSaveFacade.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"

void UDaMouSaveFacade::Initialize()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UDaMouSaveFacade::Initialize"));
}

void UDaMouSaveFacade::Shutdown()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UDaMouSaveFacade::Shutdown"));
}

namespace
{
	UAbilitySystemComponent* GetASC(const AActor* TargetActor)
	{
		if (!TargetActor) { return nullptr; }
		return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TargetActor));
	}
}

bool UDaMouSaveFacade::CaptureCharacterSnapshot(const AActor* TargetActor, FDaMouCharacterSaveSnapshot& OutSnapshot) const
{
	OutSnapshot = FDaMouCharacterSaveSnapshot{};  // 防御性 reset，失败时调用方拿到默认值

	const UAbilitySystemComponent* ASC = GetASC(TargetActor);
	if (!ASC) { return false; }

	const UDaMouAttributeSet* Set = ASC->GetSet<UDaMouAttributeSet>();
	if (!Set) { return false; }

	OutSnapshot.Health         = Set->GetHealth();
	OutSnapshot.MaxHealth      = Set->GetMaxHealth();
	OutSnapshot.AttackPower    = Set->GetAttackPower();
	OutSnapshot.Defense        = Set->GetDefense();
	OutSnapshot.CritRate       = Set->GetCritRate();
	OutSnapshot.CritMultiplier = Set->GetCritMultiplier();

	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("SaveFacade::Capture %s — HP=%.1f/%.1f Atk=%.1f Def=%.1f Crit=%.2f×%.2f"),
		*GetNameSafe(TargetActor),
		OutSnapshot.Health, OutSnapshot.MaxHealth,
		OutSnapshot.AttackPower, OutSnapshot.Defense,
		OutSnapshot.CritRate, OutSnapshot.CritMultiplier);
	return true;
}

bool UDaMouSaveFacade::RestoreCharacterSnapshot(AActor* TargetActor, const FDaMouCharacterSaveSnapshot& Snapshot)
{
	UAbilitySystemComponent* ASC = GetASC(TargetActor);
	if (!ASC) { return false; }

	// 顺序敏感：先 Restore MaxHealth（让 Health clamp 上限正确），再 Restore Health
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetMaxHealthAttribute(),      Snapshot.MaxHealth);
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetHealthAttribute(),         Snapshot.Health);
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetAttackPowerAttribute(),    Snapshot.AttackPower);
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetDefenseAttribute(),        Snapshot.Defense);
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetCritRateAttribute(),       Snapshot.CritRate);
	ASC->SetNumericAttributeBase(UDaMouAttributeSet::GetCritMultiplierAttribute(), Snapshot.CritMultiplier);

	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("SaveFacade::Restore %s — HP=%.1f/%.1f Atk=%.1f Def=%.1f Crit=%.2f×%.2f"),
		*GetNameSafe(TargetActor),
		Snapshot.Health, Snapshot.MaxHealth,
		Snapshot.AttackPower, Snapshot.Defense,
		Snapshot.CritRate, Snapshot.CritMultiplier);
	return true;
}
