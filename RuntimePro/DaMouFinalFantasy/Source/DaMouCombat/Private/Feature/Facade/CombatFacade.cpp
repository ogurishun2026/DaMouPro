// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Feature/Facade/CombatFacade.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouCombatTags.h"
#include "Foundation/DaMouDamageCalc.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameFramework/Actor.h"

void UCombatFacade::Initialize()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UCombatFacade::Initialize"));
}

void UCombatFacade::Shutdown()
{
	UE_LOG(LogDaMouCombat, Verbose, TEXT("UCombatFacade::Shutdown"));
}

UAbilitySystemComponent* UCombatFacade::GetASC(const AActor* TargetActor)
{
	if (!TargetActor) { return nullptr; }
	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(const_cast<AActor*>(TargetActor));
}

bool UCombatFacade::ApplyDamage(AActor* TargetActor, const FDaMouDamageRequest& Request)
{
	UAbilitySystemComponent* TargetASC = GetASC(TargetActor);
	if (!TargetASC)
	{
		UE_LOG(LogDaMouCombat, Verbose, TEXT("CombatFacade::ApplyDamage skip — no TargetASC"));
		return false;
	}
	if (Request.AttackPower <= 0.f)
	{
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("CombatFacade::ApplyDamage skip — AttackPower=%.1f non-positive"),
			Request.AttackPower);
		return false;
	}

	// 取 Target 的 AttributeSet（拿 Defense 入参；Crit 属性不参与 Facade 路径）
	const UDaMouAttributeSet* TargetSet = TargetASC->GetSet<UDaMouAttributeSet>();
	if (!TargetSet) { return false; }

	// Foundation 层纯函数计算（audit B-1 修法：彻底绕过 Execution capture，
	// 不会读到 Source/Target 自身的暴击属性，"系统伤害"语义干净）
	FDaMouDamageRequest LocalReq = Request;
	LocalReq.DefenseStat    = TargetSet->GetDefense();
	LocalReq.CritRate       = 0.f;   // Facade 不参与暴击 RNG
	LocalReq.CritMultiplier = 1.f;

	const FDaMouDamageResult Result = DaMouDamageCalc::Calculate(LocalReq);
	if (Result.FinalDamage <= 0.f) { return false; }

	// 直接扣 Health（走 SetNumericAttributeBase 触发 PreAttributeChange clamp 到 [0, MaxHealth]）。
	// 不走 GE/Execution 路径：Facade "系统伤害"语义无 Source，避免 Execution capture
	// 读到 Target 自身的暴击属性（audit B-1）。
	bool bFound = false;
	const float CurHp = TargetASC->GetGameplayAttributeValue(
		UDaMouAttributeSet::GetHealthAttribute(), bFound);
	if (!bFound) { return false; }
	const float NewHp = CurHp - Result.FinalDamage;
	TargetASC->SetNumericAttributeBase(UDaMouAttributeSet::GetHealthAttribute(), NewHp);

	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("CombatFacade::ApplyDamage Target=%s Damage=%.1f (Parry=%s)"),
		*GetNameSafe(TargetActor), Result.FinalDamage,
		Result.bIsParry ? TEXT("yes") : TEXT("no"));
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
