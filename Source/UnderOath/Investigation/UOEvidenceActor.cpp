#include "Investigation/UOEvidenceActor.h"
#include "Core/UOGameInstance.h"
#include "GameFramework/Pawn.h"
#include "Investigation/UOCaseLibrary.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"

void AUOEvidenceActor::BeginPlay()
{
	Super::BeginPlay();
	RefreshFromState();
}

bool AUOEvidenceActor::IsCollected() const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return GameInstance && GameInstance->GetState().HasEvidence(EvidenceId);
}

void AUOEvidenceActor::SetPresentInWorld(bool bPresent)
{
	SetActorHiddenInGame(!bPresent);
	SetActorEnableCollision(bPresent);
}

void AUOEvidenceActor::RefreshFromState()
{
	SetPresentInWorld(!IsCollected());
}

FText AUOEvidenceActor::GetInteractionPrompt_Implementation() const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const UUOCaseLibrary* Library = GameInstance ? GameInstance->GetSubsystem<UUOCaseLibrary>() : nullptr;
	const FUOEvidenceDef* Def = Library ? Library->FindEvidence(EvidenceId) : nullptr;
	if (Def)
	{
		return FText::Format(FText::FromString(TEXT("Collect: {0}")), Def->Name);
	}
	return FText::FromString(TEXT("Collect evidence"));
}

bool AUOEvidenceActor::CanInteract_Implementation(AActor* Interactor) const
{
	return !EvidenceId.IsNone() && !IsCollected();
}

void AUOEvidenceActor::Interact_Implementation(AActor* Interactor)
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!GameInstance || EvidenceId.IsNone())
	{
		return;
	}

	if (!GameInstance->GetMutableState().AddEvidence(EvidenceId))
	{
		return;
	}
	SetPresentInWorld(false);

	const UUOCaseLibrary* Library = GameInstance->GetSubsystem<UUOCaseLibrary>();
	const FUOEvidenceDef* Def = Library ? Library->FindEvidence(EvidenceId) : nullptr;
	if (!Def)
	{
		UE_LOG(LogUnderOath, Warning, TEXT("Evidence \"%s\" was collected but no case file defines it."), *EvidenceId.ToString());
	}

	const APawn* Pawn = Cast<APawn>(Interactor);
	AUOPlayerController* PlayerController = Pawn ? Cast<AUOPlayerController>(Pawn->GetController()) : nullptr;
	if (PlayerController)
	{
		const FText Title = FText::Format(
			FText::FromString(TEXT("EVIDENCE LOGGED: {0}")),
			Def ? Def->Name.ToUpper() : FText::FromName(EvidenceId));
		const FText Body = Def ? Def->Description : FText::FromString(TEXT("Added to the case file."));
		PlayerController->ShowMessage(Title, Body);
	}
}
