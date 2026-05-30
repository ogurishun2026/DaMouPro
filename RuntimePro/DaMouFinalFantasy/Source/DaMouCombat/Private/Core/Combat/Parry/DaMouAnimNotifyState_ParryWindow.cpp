// Copyright DaMouFinalFantasy. All Rights Reserved.

#include "Core/Combat/Parry/DaMouAnimNotifyState_ParryWindow.h"
#include "Core/Combat/Parry/DaMouParryComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"

UDaMouAnimNotifyState_ParryWindow::UDaMouAnimNotifyState_ParryWindow() = default;

namespace
{
	UDaMouParryComponent* ResolveParryComponent(USkeletalMeshComponent* MeshComp)
	{
		if (MeshComp == nullptr)
		{
			return nullptr;
		}
		AActor* Owner = MeshComp->GetOwner();
		if (Owner == nullptr)
		{
			return nullptr;
		}
		return Owner->FindComponentByClass<UDaMouParryComponent>();
	}

	float ResolveWorldSeconds(USkeletalMeshComponent* MeshComp)
	{
		if (MeshComp == nullptr)
		{
			return 0.f;
		}
		if (UWorld* World = MeshComp->GetWorld())
		{
			return World->GetTimeSeconds();
		}
		return 0.f;
	}
}

void UDaMouAnimNotifyState_ParryWindow::NotifyBegin(USkeletalMeshComponent* MeshComp,
                                                    UAnimSequenceBase* Animation,
                                                    float TotalDuration,
                                                    const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (UDaMouParryComponent* Parry = ResolveParryComponent(MeshComp))
	{
		Parry->OnParryWindowOpened(ResolveWorldSeconds(MeshComp));
	}
}

void UDaMouAnimNotifyState_ParryWindow::NotifyEnd(USkeletalMeshComponent* MeshComp,
                                                  UAnimSequenceBase* Animation,
                                                  const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (UDaMouParryComponent* Parry = ResolveParryComponent(MeshComp))
	{
		Parry->OnParryWindowClosed(ResolveWorldSeconds(MeshComp));
	}
}

#if WITH_EDITOR
FString UDaMouAnimNotifyState_ParryWindow::GetNotifyName_Implementation() const
{
	return TEXT("ParryWindow");
}
#endif
