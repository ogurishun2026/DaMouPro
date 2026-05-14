// Copyright DaMouFinalFantasy. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "EInputContextType.generated.h"

UENUM(BlueprintType)
enum class EInputContextType : uint8
{
	Menu			UMETA(DisplayName = "Menu"),
	Dialogue		UMETA(DisplayName = "Dialogue"),
	Combat			UMETA(DisplayName = "Combat"),
	Exploration		UMETA(DisplayName = "Exploration"),

	Count			UMETA(Hidden)
};

namespace DaMouInput
{
	inline constexpr int32 MenuContextPriority        = 1;
	inline constexpr int32 DialogueContextPriority    = 2;
	inline constexpr int32 CombatContextPriority      = 3;
	inline constexpr int32 ExplorationContextPriority = 4;

	inline int32 GetContextPriority(EInputContextType Context)
	{
		switch (Context)
		{
		case EInputContextType::Menu:        return MenuContextPriority;
		case EInputContextType::Dialogue:    return DialogueContextPriority;
		case EInputContextType::Combat:      return CombatContextPriority;
		case EInputContextType::Exploration: return ExplorationContextPriority;
		default:                             return ExplorationContextPriority;
		}
	}
}
