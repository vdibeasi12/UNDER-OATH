#include "Core/UOGameInstance.h"
#include "Core/UOSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "UnderOath.h"

namespace
{
	const int32 SaveUserIndex = 0;
}

FString UUOGameInstance::GetDefaultSaveSlot()
{
	return TEXT("UnderOath_Slot1");
}

void UUOGameInstance::StartNewGame()
{
	State.Reset();
	UE_LOG(LogUnderOath, Log, TEXT("New game state created."));
}

bool UUOGameInstance::HasSaveGame() const
{
	return UGameplayStatics::DoesSaveGameExist(GetDefaultSaveSlot(), SaveUserIndex);
}

bool UUOGameInstance::SaveToSlot(const FTransform& PlayerTransform, const FRotator& ControlRotation)
{
	UUOSaveGame* Save = Cast<UUOSaveGame>(UGameplayStatics::CreateSaveGameObject(UUOSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}

	Save->SaveVersion = UUOSaveGame::CurrentSaveVersion;
	Save->State = State;
	Save->PlayerTransform = PlayerTransform;
	Save->ControlRotation = ControlRotation;
	Save->SavedAtUtc = FDateTime::UtcNow();

	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, GetDefaultSaveSlot(), SaveUserIndex);
	UE_LOG(LogUnderOath, Log, TEXT("Save to slot %s: %s"), *GetDefaultSaveSlot(), bSaved ? TEXT("ok") : TEXT("FAILED"));
	return bSaved;
}

bool UUOGameInstance::LoadFromSlot(FTransform& OutPlayerTransform, FRotator& OutControlRotation)
{
	UUOSaveGame* Save = Cast<UUOSaveGame>(UGameplayStatics::LoadGameFromSlot(GetDefaultSaveSlot(), SaveUserIndex));
	if (!Save)
	{
		UE_LOG(LogUnderOath, Warning, TEXT("No readable save in slot %s."), *GetDefaultSaveSlot());
		return false;
	}

	State = Save->State;
	State.EnsureValid();
	OutPlayerTransform = Save->PlayerTransform;
	OutControlRotation = Save->ControlRotation;
	return true;
}

bool UUOGameInstance::RecordDiscovery(FName DiscoveryId)
{
	return State.AddDiscovery(DiscoveryId);
}

bool UUOGameInstance::RecordDecision(FName MissionId, FName DecisionId, FName ChoiceId)
{
	return State.RecordDecision(MissionId, DecisionId, ChoiceId);
}

int32 UUOGameInstance::ModifyReputation(EUOReputationStat Stat, int32 Delta)
{
	return State.ModifyReputation(Stat, Delta);
}

int32 UUOGameInstance::GetReputation(EUOReputationStat Stat) const
{
	return State.GetReputation(Stat);
}
