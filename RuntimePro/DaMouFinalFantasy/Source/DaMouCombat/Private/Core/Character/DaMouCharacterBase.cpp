// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Character/DaMouCharacterBase.h"
#include "Core/GAS/DaMouAttributeSet.h"
#include "Core/Animation/DaMouPaperFlipbookComponent.h"
#include "Foundation/DaMouLog.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "GameplayCueInterface.h"

ADaMouCharacterBase::ADaMouCharacterBase()
{
	PrimaryActorTick.bCanEverTick = false;

	// CDO 阶段创建：子对象生命周期与 Actor 绑定，避免运行时 NewObject + Outer 串错。
	AbilitySystem = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystem"));
	AttributeSet  = CreateDefaultSubobject<UDaMouAttributeSet>(TEXT("Attributes"));
	PaperFlipbookComp = CreateDefaultSubobject<UDaMouPaperFlipbookComponent>(TEXT("PaperFlipbook"));

	// 立即把 AttributeSet 注册到 ASC 的 SpawnedAttributes —— 必须在构造器里做，
	// 不能延后到 BeginPlay：派生类或装备系统可能在 PostInitializeComponents
	// 阶段就 ApplyGameplayEffect（出生 buff / 装备 GE），那时若未注册，
	// PostGameplayEffectExecute 静默不触发，伤害/buff 丢失且零 warning。
	if (AttributeSet)
	{
		AbilitySystem->AddAttributeSetSubobject(AttributeSet.Get());
	}

	// 单机阶段：不 Replicate。未来联机时改 ReplicationMode + bReplicates，统一在此处。
	AbilitySystem->SetIsReplicated(false);
	bReplicates = false;
}

UAbilitySystemComponent* ADaMouCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystem;
}

void ADaMouCharacterBase::HandleGameplayCue(
	UObject* /*Self*/,
	FGameplayTag GameplayCueTag,
	EGameplayCueEvent::Type EventType,
	const FGameplayCueParameters& Parameters)
{
	// 占位接收：当前阶段无蓝图 Cue Notify 资产，C++ 这边 UE_LOG + 记录最后接收
	// 的 Tag 供单测断言。未来美术资产到位后，蓝图 Cue Notify 会接管表现，
	// 本 handler 仍可保留做 telemetry / debug 用途。
	LastReceivedCueTag = GameplayCueTag;
	++ReceivedCueCount;

	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("%s: GameplayCue %s event=%d (instigator=%s)"),
		*GetName(), *GameplayCueTag.ToString(), (int32)EventType,
		Parameters.Instigator.IsValid() ? *Parameters.Instigator->GetName() : TEXT("null"));
}

void ADaMouCharacterBase::BeginPlay()
{
	Super::BeginPlay();

	if (!ensure(AbilitySystem))
	{
		return;
	}

	// AttributeSet 注册已在构造器里完成（GE Apply 不依赖 BeginPlay 时机）。
	// 这里只串 OwnerActor/AvatarActor 链 + 发默认 ability 列表。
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

void ADaMouCharacterBase::NotifyDamageTaken(float Amount, float NewHealth, AActor* DamageInstigator)
{
	// 0 / 负数（治疗或溢出 clamp）不广播 OnDamageTaken — Amount 语义是"实际造成的伤害"。
	if (Amount > 0.f)
	{
		OnDamageTaken.Broadcast(Amount, DamageInstigator);
	}

	// 死亡判定：Health 归零 + 第一次。NewHealth 来自 AttributeSet PostGameplayEffectExecute
	// 调用时已经 clamp 过 [0, MaxHealth]，所以 ≤ 0 实际就是 == 0。
	if (!bDeathBroadcasted && NewHealth <= 0.f)
	{
		bDeathBroadcasted = true;
		OnDied.Broadcast();
		UE_LOG(LogDaMouCombat, Log, TEXT("%s: died (last damage %.1f from %s)"),
			*GetName(), Amount,
			DamageInstigator ? *DamageInstigator->GetName() : TEXT("null"));
	}
}

void ADaMouCharacterBase::SetAnimState(EDaMouAnimState NewState, bool bForceRestart)
{
	if (PaperFlipbookComp)
	{
		PaperFlipbookComp->SetAnimState(NewState, bForceRestart);
	}
}

void ADaMouCharacterBase::SetInCombat(bool bInCombat)
{
	if (PaperFlipbookComp)
	{
		PaperFlipbookComp->SetInCombat(bInCombat);
	}
}
