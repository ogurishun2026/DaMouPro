// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Character/DaMouPlayerCharacter.h"
#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "EnhancedInputComponent.h"
#include "Foundation/DaMouLog.h"
#include "InputAction.h"

ADaMouPlayerCharacter::ADaMouPlayerCharacter()
{
	// 占位构造：未来这里挂 Camera / SpringArm。
}

void ADaMouPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!EIC)
	{
		UE_LOG(LogDaMouCombat, Warning,
			TEXT("%s: PlayerInputComponent is not UEnhancedInputComponent — Ability input bindings skipped"),
			*GetName());
		return;
	}

	int32 BoundCount = 0;
	for (const TPair<TObjectPtr<UInputAction>, TSubclassOf<UGameplayAbility>>& Pair : AbilityInputBindings)
	{
		UInputAction* IA = Pair.Key;
		if (!IA || !Pair.Value)
		{
			continue;
		}

		// ETriggerEvent::Started — 按下瞬间触发；hold/charge Ability 内部用 AbilityTask 处理。
		// 用 lambda 包裹一层 SourceAction，便于在 handler 里反查映射。
		EIC->BindActionValueLambda(IA, ETriggerEvent::Started,
			[this, IA](const FInputActionValue& Value)
			{
				HandleAbilityInputTriggered(Value, IA);
			});
		++BoundCount;
	}

	UE_LOG(LogDaMouCombat, Log,
		TEXT("%s: Bound %d Ability input mappings"), *GetName(), BoundCount);
}

void ADaMouPlayerCharacter::HandleAbilityInputTriggered(const FInputActionValue& /*Value*/, UInputAction* SourceAction)
{
	if (!SourceAction) { return; }

	if (const TSubclassOf<UGameplayAbility>* AbilityClass = AbilityInputBindings.Find(SourceAction))
	{
		TryActivateAbilityFromInput(*AbilityClass);
	}
}

bool ADaMouPlayerCharacter::TryActivateAbilityFromInput(TSubclassOf<UGameplayAbility> InAbilityClass)
{
	if (!InAbilityClass) { return false; }

	UAbilitySystemComponent* ASC = GetAbilitySystemComponent();
	if (!ASC) { return false; }

	const bool bActivated = ASC->TryActivateAbilityByClass(InAbilityClass);
	UE_LOG(LogDaMouCombat, Verbose,
		TEXT("%s: TryActivateAbilityByClass(%s) → %s"),
		*GetName(), *InAbilityClass->GetName(), bActivated ? TEXT("ok") : TEXT("failed"));
	return bActivated;
}
