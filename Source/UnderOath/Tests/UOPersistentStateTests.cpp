#include "CoreMinimal.h"
#include "Core/UOGameInstance.h"
#include "Core/UOGameTypes.h"
#include "Core/UOSaveGame.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOReputationTest,
	"UnderOath.State.Reputation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOReputationTest::RunTest(const FString& Parameters)
{
	FUOPersistentState State;

	TestEqual(TEXT("Integrity starts at 50"), State.GetReputation(EUOReputationStat::PoliceIntegrity), 50);
	TestEqual(TEXT("Criminal influence starts at 0"), State.GetReputation(EUOReputationStat::CriminalInfluence), 0);

	// Taking a bribe, per the design brief.
	State.ModifyReputation(EUOReputationStat::CriminalInfluence, 10);
	State.ModifyReputation(EUOReputationStat::PoliceIntegrity, -15);
	State.ModifyReputation(EUOReputationStat::InternalAffairsSuspicion, 8);

	TestEqual(TEXT("Criminal influence rose"), State.GetReputation(EUOReputationStat::CriminalInfluence), 10);
	TestEqual(TEXT("Integrity fell"), State.GetReputation(EUOReputationStat::PoliceIntegrity), 35);
	TestEqual(TEXT("IA suspicion rose"), State.GetReputation(EUOReputationStat::InternalAffairsSuspicion), 8);
	TestEqual(TEXT("Unrelated stat is untouched"), State.GetReputation(EUOReputationStat::PartnerLoyalty), 50);

	TestEqual(TEXT("Clamps at 100"), State.ModifyReputation(EUOReputationStat::DepartmentTrust, 500), 100);
	TestEqual(TEXT("Clamps at 0"), State.ModifyReputation(EUOReputationStat::DepartmentTrust, -500), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUODecisionHistoryTest,
	"UnderOath.State.DecisionHistory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUODecisionHistoryTest::RunTest(const FString& Parameters)
{
	FUOPersistentState State;

	TestTrue(TEXT("First record is accepted"), State.RecordDecision(TEXT("M02"), TEXT("M02_Suspect"), TEXT("UnofficialDeal")));
	TestFalse(TEXT("A decision cannot be rewritten"), State.RecordDecision(TEXT("M02"), TEXT("M02_Suspect"), TEXT("ArrestNow")));
	TestTrue(TEXT("Choice can be queried"), State.HasChoice(TEXT("M02_Suspect"), TEXT("UnofficialDeal")));
	TestFalse(TEXT("Other choice is not set"), State.HasChoice(TEXT("M02_Suspect"), TEXT("ArrestNow")));
	TestEqual(TEXT("History has one entry"), State.DecisionHistory.Num(), 1);

	TestTrue(TEXT("New discovery is recorded"), State.AddDiscovery(TEXT("captain_reed")));
	TestFalse(TEXT("Duplicate discovery is ignored"), State.AddDiscovery(TEXT("captain_reed")));
	TestFalse(TEXT("None is ignored"), State.AddDiscovery(NAME_None));
	TestEqual(TEXT("One discovery stored"), State.Discoveries.Num(), 1);

	State.Reset();
	TestEqual(TEXT("Reset clears history"), State.DecisionHistory.Num(), 0);
	TestEqual(TEXT("Reset clears discoveries"), State.Discoveries.Num(), 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOSaveRoundTripTest,
	"UnderOath.Save.RoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOSaveRoundTripTest::RunTest(const FString& Parameters)
{
	const FString Slot = TEXT("UnderOath_AutomationTest");
	const int32 UserIndex = 0;

	UUOSaveGame* Save = Cast<UUOSaveGame>(UGameplayStatics::CreateSaveGameObject(UUOSaveGame::StaticClass()));
	if (!TestNotNull(TEXT("Save object created"), Save))
	{
		return false;
	}

	Save->State.ModifyReputation(EUOReputationStat::WitnessConfidence, 20);
	Save->State.RecordDecision(TEXT("M05"), TEXT("M05_Eddie"), TEXT("ProtectedInformant"));
	Save->State.AddDiscovery(TEXT("briefing_board"));
	Save->PlayerTransform = FTransform(FRotator(0.0, 90.0, 0.0), FVector(1500.0, -1000.0, 98.0));
	Save->ControlRotation = FRotator(-10.0, 45.0, 0.0);

	if (!TestTrue(TEXT("Save written"), UGameplayStatics::SaveGameToSlot(Save, Slot, UserIndex)))
	{
		return false;
	}

	UUOSaveGame* Loaded = Cast<UUOSaveGame>(UGameplayStatics::LoadGameFromSlot(Slot, UserIndex));
	UGameplayStatics::DeleteGameInSlot(Slot, UserIndex);

	if (!TestNotNull(TEXT("Save read back"), Loaded))
	{
		return false;
	}

	TestEqual(TEXT("Save version"), Loaded->SaveVersion, static_cast<int32>(UUOSaveGame::CurrentSaveVersion));
	TestEqual(TEXT("Reputation survives"), Loaded->State.GetReputation(EUOReputationStat::WitnessConfidence), 70);
	TestTrue(TEXT("Decision survives"), Loaded->State.HasChoice(TEXT("M05_Eddie"), TEXT("ProtectedInformant")));
	TestTrue(TEXT("Discovery survives"), Loaded->State.HasDiscovery(TEXT("briefing_board")));
	TestTrue(TEXT("Player location survives"), Loaded->PlayerTransform.GetLocation().Equals(FVector(1500.0, -1000.0, 98.0), 0.01));
	TestTrue(TEXT("Control rotation survives"), Loaded->ControlRotation.Equals(FRotator(-10.0, 45.0, 0.0), 0.01));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOSaveSlotsAndSettingsTest,
	"UnderOath.Save.SlotsAndSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOSaveSlotsAndSettingsTest::RunTest(const FString& Parameters)
{
	// Every slot has its own file name.
	TSet<FString> Names;
	for (int32 SlotIndex = 0; SlotIndex < UUOGameInstance::TotalSlotCount; ++SlotIndex)
	{
		Names.Add(UUOGameInstance::GetSlotName(SlotIndex));
	}
	TestEqual(TEXT("Slot names are unique"), Names.Num(), static_cast<int32>(UUOGameInstance::TotalSlotCount));

	// Saves made before slots existed used this name; it must stay slot 1.
	TestTrue(TEXT("Slot 1 keeps the original file name"), UUOGameInstance::GetSlotName(0) == TEXT("UnderOath_Slot1"));

	FUOUserSettings Settings;
	TestEqual(TEXT("Default mouse sensitivity"), Settings.MouseSensitivity, 1.0f);
	TestFalse(TEXT("Stick is not inverted by default"), Settings.bInvertStickY);

	Settings.MouseSensitivity = 99.0f;
	Settings.StickSensitivity = -5.0f;
	Settings.Clamp();
	TestEqual(TEXT("Mouse sensitivity is capped"), Settings.MouseSensitivity, FUOUserSettings::MaxSensitivity);
	TestEqual(TEXT("Stick sensitivity has a floor"), Settings.StickSensitivity, FUOUserSettings::MinSensitivity);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
