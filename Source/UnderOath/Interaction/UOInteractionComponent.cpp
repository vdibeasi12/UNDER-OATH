#include "Interaction/UOInteractionComponent.h"
#include "Interaction/UOInteractable.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UUOInteractionComponent::UUOInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.1f;
}

void UUOInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	FocusedActor = FindBestInteractable();
}

bool UUOInteractionComponent::TryInteract()
{
	// Refresh first so a press never acts on a target that is up to 0.1s stale.
	FocusedActor = FindBestInteractable();

	AActor* Target = FocusedActor.Get();
	if (!Target)
	{
		return false;
	}

	IUOInteractable::Execute_Interact(Target, GetOwner());
	return true;
}

FText UUOInteractionComponent::GetFocusedPrompt() const
{
	AActor* Target = FocusedActor.Get();
	if (!Target)
	{
		return FText::GetEmpty();
	}
	return IUOInteractable::Execute_GetInteractionPrompt(Target);
}

AActor* UUOInteractionComponent::FindBestInteractable() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	UWorld* World = GetWorld();
	if (!Pawn || !World)
	{
		return nullptr;
	}

	const FVector Origin = Pawn->GetActorLocation();

	FVector ViewDir = Pawn->GetControlRotation().Vector();
	ViewDir.Z = 0.0;
	if (!ViewDir.Normalize())
	{
		ViewDir = Pawn->GetActorForwardVector();
	}

	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(ECC_WorldStatic);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);

	FCollisionQueryParams QueryParams(FName(TEXT("UOInteractionQuery")), false, Pawn);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(InteractionRadius), QueryParams);

	AActor* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		const UPrimitiveComponent* Component = Overlap.GetComponent();
		if (!Candidate || !Component || !Candidate->Implements<UUOInteractable>())
		{
			continue;
		}
		if (!IUOInteractable::Execute_CanInteract(Candidate, GetOwner()))
		{
			continue;
		}

		FVector ToTarget = Component->Bounds.Origin - Origin;
		ToTarget.Z = 0.0;
		const float Distance = static_cast<float>(ToTarget.Size());
		const float Facing = Distance > KINDA_SMALL_NUMBER ? static_cast<float>(FVector::DotProduct(ViewDir, ToTarget / Distance)) : 1.0f;

		// Ignore things behind the camera unless the player is standing right on them.
		if (Distance > 120.0f && Facing < 0.1f)
		{
			continue;
		}

		const float Score = Distance * (1.6f - Facing);
		if (Score < BestScore)
		{
			BestScore = Score;
			Best = Candidate;
		}
	}

	return Best;
}
