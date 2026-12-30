#include "Core/UOGameInstance.h"
#include "Core/UOSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "UnderOath.h"

namespace
{
	const int32 SaveUserIndex = 0;
	const TCHAR* SettingsSlotName = TEXT("UnderOath_Settings");
}

FString UUOGameInstance::GetSlotName(int32 SlotIndex)
{
	if (SlotIndex == AutoSlotIndex)
	{
		return TEXT("UnderOath_Auto");
	}
	return FString::Printf(TEXT("UnderOath_Slot%d"), FMath::Clamp(SlotIndex, 0, ManualSlotCount - 1) + 1);
}

void UUOGameInstance::Init()
{
	Super::Init();

	if (UGameplayStatics::DoesSaveGameExist(SettingsSlotName, SaveUserIndex))
	{
		if (const UUOSettingsSave* Saved = Cast<UUOSettingsSave>(UGameplayStatics::LoadGameFromSlot(SettingsSlotName, SaveUserIndex)))
		{
			UserSettings = Saved->Settings;
			UserSettings.Clamp();
			PendingProfile = Saved->Profile;
		}
	}
}

void UUOGameInstance::SaveUserSettings()
{
	UserSettings.Clamp();
	UUOSettingsSave* Save = Cast<UUOSettingsSave>(UGameplayStatics::CreateSaveGameObject(UUOSettingsSave::StaticClass()));
	if (Save)
	{
		Save->Settings = UserSettings;
		Save->Profile = PendingProfile;
		UGameplayStatics::SaveGameToSlot(Save, SettingsSlotName, SaveUserIndex);
	}
}

void UUOGameInstance::StartNewGame()
{
	State.Reset();

	// Who the detective is, and the small head start their background gives.
	State.Profile = PendingProfile;
	const FUOCharacterOptions::FBackground& Background = FUOCharacterOptions::Background(State.Profile.Background);
	State.ModifyReputation(Background.Stat, Background.Bonus);

	UE_LOG(LogUnderOath, Log, TEXT("New game state created for Detective %s."), *FUOCharacterOptions::Name(State.Profile.NameIndex));
}

bool UUOGameInstance::HasSaveGame() const
{
	for (int32 SlotIndex = 0; SlotIndex < TotalSlotCount; ++SlotIndex)
	{
		if (UGameplayStatics::DoesSaveGameExist(GetSlotName(SlotIndex), SaveUserIndex))
		{
			return true;
		}
	}
	return false;
}

bool UUOGameInstance::SaveToSlot(int32 SlotIndex, const FTransform& PlayerTransform, const FRotator& ControlRotation, const FString& Summary)
{
	if (SlotIndex < 0 || SlotIndex >= TotalSlotCount)
	{
		return false;
	}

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
	Save->Summary = Summary;

	const FString SlotName = GetSlotName(SlotIndex);
	const bool bSaved = UGameplayStatics::SaveGameToSlot(Save, SlotName, SaveUserIndex);
	UE_LOG(LogUnderOath, Log, TEXT("Save to slot %s: %s"), *SlotName, bSaved ? TEXT("ok") : TEXT("FAILED"));
	return bSaved;
}

bool UUOGameInstance::LoadFromSlot(int32 SlotIndex, FTransform& OutPlayerTransform, FRotator& OutControlRotation)
{
	if (SlotIndex < 0 || SlotIndex >= TotalSlotCount)
	{
		return false;
	}

	const FString SlotName = GetSlotName(SlotIndex);
	UUOSaveGame* Save = Cast<UUOSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, SaveUserIndex));
	if (!Save)
	{
		UE_LOG(LogUnderOath, Warning, TEXT("No readable save in slot %s."), *SlotName);
		return false;
	}

	State = Save->State;
	State.EnsureValid();
	OutPlayerTransform = Save->PlayerTransform;
	OutControlRotation = Save->ControlRotation;
	return true;
}

FUOSaveSlotInfo UUOGameInstance::GetSlotInfo(int32 SlotIndex) const
{
	FUOSaveSlotInfo Info;
	if (SlotIndex < 0 || SlotIndex >= TotalSlotCount)
	{
		return Info;
	}

	const FString SlotName = GetSlotName(SlotIndex);
	if (!UGameplayStatics::DoesSaveGameExist(SlotName, SaveUserIndex))
	{
		return Info;
	}

	if (const UUOSaveGame* Save = Cast<UUOSaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, SaveUserIndex)))
	{
		Info.bExists = true;
		Info.Summary = Save->Summary.IsEmpty() ? FString(TEXT("Saved game")) : Save->Summary;
		Info.SavedAtUtc = Save->SavedAtUtc;
	}
	return Info;
}

int32 UUOGameInstance::FindMostRecentSlot() const
{
	int32 BestSlot = INDEX_NONE;
	FDateTime BestTime = FDateTime::MinValue();
	for (int32 SlotIndex = 0; SlotIndex < TotalSlotCount; ++SlotIndex)
	{
		const FUOSaveSlotInfo Info = GetSlotInfo(SlotIndex);
		if (Info.bExists && (BestSlot == INDEX_NONE || Info.SavedAtUtc > BestTime))
		{
			BestSlot = SlotIndex;
			BestTime = Info.SavedAtUtc;
		}
	}
	return BestSlot;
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
