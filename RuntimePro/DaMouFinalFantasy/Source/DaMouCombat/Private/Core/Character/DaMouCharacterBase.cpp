// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Character/DaMouCharacterBase.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"

ADaMouCharacterBase::ADaMouCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// CDO 阶段创建：子对象生命周期与 Actor 绑定，避免运行时 NewObject + Outer 串错。
	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AttributeSet  = CreateDefaultSubobject<UDaMouAttributeSet>(TEXT("Attributes"));

	// 单机阶段：不 Replicate。未来联机时改 ReplicationMode + bReplicates，统一在此处。
	AbilitySystem->SetIsReplicated(false);
	bReplicates = false;
}

UAbilitySystemComponent* ADaMouCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ADaMouCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (!ensure(AbilitySystem))
	{
		return;
	}

	// OwnerActor==AvatarActor==self：ADR-0014 §Open Items 阶段决策。
	AbilitySystem->InitAbilityActorInfo(this, this);

	// 单机阶段 HasAuthority() 永远 true，但显式守卫为未来联机预留。
	if (HasAuthority())
	{
		for (const TSubclassOf<UGameplayAbility>& AbilityClass : DefaultAbilities)
		{
			if (!AbilityClass) { continue; }
			AbilitySystem->GiveAbility(FGameplayAbilitySpec(AbilityClass, /*Level=*/1, /*InputID=*/INDEX_NONE, this));
		}
		UE_LOG(LogDaMouCombat, Verbose,
			TEXT("%s: granted %d default abilities"), *GetName(), DefaultAbilities.Num());
	}
}
