// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "InputSystem/DaMouInputConfig.h"
#include "InputMappingContext.h"
#include "InputAction.h"

UInputMappingContext* UDaMouInputConfig::FindContext(EInputContextType ContextType) const
{
	for (const FDaMouInputContextEntry& Entry : Contexts)
	{
		if (Entry.ContextType == ContextType)
		{
			return Entry.MappingContext;
		}
	}
	return nullptr;
}

int32 UDaMouInputConfig::GetEffectivePriority(EInputContextType ContextType) const
{
	for (const FDaMouInputContextEntry& Entry : Contexts)
	{
		if (Entry.ContextType == ContextType)
		{
			return Entry.PriorityOverride > 0
				? Entry.PriorityOverride
				: DaMouInput::GetContextPriority(ContextType);
		}
	}
	return DaMouInput::GetContextPriority(ContextType);
}

bool UDaMouInputConfig::IsValidConfig(FString& OutError) const
{
	TSet<EInputContextType> Seen;
	for (const FDaMouInputContextEntry& Entry : Contexts)
	{
		if (Entry.MappingContext == nullptr)
		{
			OutError = FString::Printf(TEXT("Context %s has null MappingContext"),
				*UEnum::GetValueAsString(Entry.ContextType));
			return false;
		}
		Seen.Add(Entry.ContextType);
	}

	for (uint8 i = 0; i < static_cast<uint8>(EInputContextType::Count); ++i)
	{
		const EInputContextType Ctx = static_cast<EInputContextType>(i);
		if (!Seen.Contains(Ctx))
		{
			OutError = FString::Printf(TEXT("Missing Context entry for %s"),
				*UEnum::GetValueAsString(Ctx));
			return false;
		}
	}

	if (MoveAction == nullptr || AttackAction == nullptr ||
	    ParryAction == nullptr || DodgeAction == nullptr ||
	    SelectAction == nullptr)
	{
		OutError = TEXT("One or more required InputActions are null");
		return false;
	}

	return true;
}
