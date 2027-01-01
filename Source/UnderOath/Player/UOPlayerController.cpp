#include "Player/UOPlayerController.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/UOCombatComponent.h"
#include "Combat/UOEnemyCharacter.h"
#include "Core/UOGameInstance.h"
#include "Core/UOGameMode.h"
#include "Dialogue/UODialogueLibrary.h"
#include "Endings/UOCareerSummary.h"
#include "Endings/UOEndingLibrary.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "EngineUtils.h"
#include "Interaction/UOInteractionComponent.h"
#include "Investigation/UOCaseLibrary.h"
#include "Investigation/UOEvidenceActor.h"
#include "Investigation/UOSuspectCharacter.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Missions/UOMissionLibrary.h"
#include "Organizations/UOOrganizationLibrary.h"
#include "Player/UOPlayerCharacter.h"
#include "TimerManager.h"
#include "UI/SUOCaseFilePanel.h"
#include "UI/SUOMissionResultPanel.h"
#include "UI/UOHUD.h"
#include "Vehicles/UOVehicle.h"
#include "World/UOAmbientLife.h"
#include "World/UODispatch.h"
#include "World/UOPlates.h"
#include "World/UOStashes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Interaction/UOInteractableActor.h"
#include "Missions/UOMissionTypes.h"
#include "World/UOPlaceholderMaterial.h"
#include "Dialogue/UODialogueTypes.h"
#include "UnderOath.h"
#include "Widgets/SWidget.h"

AUOPlayerController::AUOPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AUOPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	if (PlayerCameraManager)
	{
		PlayerCameraManager->ViewPitchMin = -70.0f;
		PlayerCameraManager->ViewPitchMax = 55.0f;
	}

	// The HUD actor may not have begun play yet, so the menu is opened from Tick.
	bPendingMainMenu = true;
}

void AUOPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!IsLocalController())
	{
		return;
	}

	if (bPendingMainMenu && GetUOHUD())
	{
		bPendingMainMenu = false;
		OpenMainMenu();
	}

	UpdateInputDevice();

	// The phone: P, or up on the D-pad. On foot or in a car.
	if (!IsModalOpen() && GetPawn() && (WasInputKeyJustPressed(EKeys::P) || WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up)))
	{
		StartDialogue(FName(TEXT("phone")));
	}

	// The police computer: C, or LB. Only from the driver's seat of the police car.
	if (!IsModalOpen() && DrivenVehicle && DrivenVehicle->IsPoliceCar() && (WasInputKeyJustPressed(EKeys::C) || WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder)))
	{
		StartDialogue(FName(TEXT("mdt")));
	}

	if (!IsModalOpen())
	{
		RefreshPrompt();

		// Missions are a pure function of the state, so a few checks a second is plenty.
		MissionCheckCountdown -= DeltaSeconds;
		if (MissionCheckCountdown <= 0.0f)
		{
			MissionCheckCountdown = 0.25f;
			UpdateMissions(false);
		}

		UpdatePhoneRinging(DeltaSeconds);
		UpdateComputerRequests();
	}
}

void AUOPlayerController::UpdateComputerRequests()
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* Body = GetPawn();
	if (!GameInstance || !Body)
	{
		return;
	}

	const FName PlateRequest(TEXT("mdt_plate"));
	const FName CallRequest(TEXT("mdt_call"));
	const bool bPlate = GameInstance->GetState().IsGearOn(PlateRequest);
	const bool bCall = GameInstance->GetState().IsGearOn(CallRequest);
	if (!bPlate && !bCall)
	{
		return;
	}
	GameInstance->GetMutableState().SetGear(PlateRequest, false);
	GameInstance->GetMutableState().SetGear(CallRequest, false);

	const FVector2D Here(Body->GetActorLocation().X, Body->GetActorLocation().Y);
	AUODispatch* Dispatch = Cast<AUODispatch>(UGameplayStatics::GetActorOfClass(this, AUODispatch::StaticClass()));

	if (bCall)
	{
		ShowMessage(
			FText::FromString(TEXT("POLICE COMPUTER: CURRENT CALL")),
			FText::FromString(Dispatch ? Dispatch->DescribeCall(Here) : FString(TEXT("Dispatch is not answering."))),
			8.0f);
		return;
	}

	AUOAmbientLife* Life = Cast<AUOAmbientLife>(UGameplayStatics::GetActorOfClass(this, AUOAmbientLife::StaticClass()));
	int32 Car = INDEX_NONE;
	int32 Identity = 0;
	int32 RoadSegment = INDEX_NONE;
	if (!Life || !Life->FindNearestCar(Here, 3500.0f, Car, Identity, RoadSegment))
	{
		ShowMessage(
			FText::FromString(TEXT("POLICE COMPUTER: PLATE CHECK")),
			FText::FromString(TEXT("No vehicle close enough to read. Get within about 35 m of a car in traffic and try again.")),
			6.0f);
		return;
	}

	const FUOPlateRecord Record = FUOPlates::Lookup(Identity);
	FString Report = FUOPlates::Describe(Record);
	if (Record.Status == EUOPlateStatus::Stolen)
	{
		if (Dispatch && Dispatch->StartPursuitFrom(RoadSegment, Here))
		{
			// The driver has seen a police car sit on his bumper and does not wait to find out why.
			Life->RemoveCar(Car);
			Report += TEXT(" The driver has seen you reading his plate and is running. It is the red car under the red marker. Stay on its tail.");
			GameInstance->ModifyReputation(EUOReputationStat::DepartmentTrust, 1);
		}
		else
		{
			Report += TEXT(" You are already on a call, so you radio the plate in for another unit and let it go.");
		}
	}
	else if (Record.Status == EUOPlateStatus::Expired)
	{
		Report += TEXT(" A ticket will go out in the post.");
	}
	ShowMessage(FText::FromString(TEXT("POLICE COMPUTER: PLATE CHECK")), FText::FromString(Report), 11.0f);
}

void AUOPlayerController::UpdatePhoneRinging(float DeltaSeconds)
{
	PhoneReminderCountdown -= DeltaSeconds;
	PhoneCheckCountdown -= DeltaSeconds;
	if (PhoneCheckCountdown > 0.0f)
	{
		return;
	}
	PhoneCheckCountdown = 2.0f;

	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const UUODialogueLibrary* Library = GameInstance ? GameInstance->GetSubsystem<UUODialogueLibrary>() : nullptr;
	const FUODialogue* Phone = Library ? Library->FindDialogue(FName(TEXT("phone"))) : nullptr;
	if (!Phone || !GetPawn())
	{
		return;
	}

	// Nobody rings while the detective is under a cover identity; the call waits.
	FText CoverZone;
	float Suspicion = 0.0f;
	if (GetCover(CoverZone, Suspicion))
	{
		return;
	}

	// Hidden finds: say how many, out of how many, whenever the number goes up.
	int32 StashesFound = 0;
	for (const FUOStash& Stash : UOStashes::All())
	{
		if (GameInstance->GetState().HasDiscovery(FName(*FString::Printf(TEXT("stash_%s_found"), Stash.Id))))
		{
			++StashesFound;
		}
	}
	if (StashesCounted >= 0 && StashesFound > StashesCounted)
	{
		StashesCounted = StashesFound;
		ShowMessage(
			FText::FromString(TEXT("HIDDEN FIND")),
			FText::FromString(FString::Printf(TEXT("%d of %d found in Blackridge. None of them are on the compass."), StashesFound, UOStashes::All().Num())),
			6.0f);
		return;
	}
	StashesCounted = StashesFound;

	const FName Opening = Phone->ResolveStart(GameInstance->GetState());
	if (Opening == Phone->DefaultStart)
	{
		LastRungCall = NAME_None;
		return;
	}

	// A new call rings at once. One that is being ignored rings again every so often.
	if (Opening != LastRungCall || PhoneReminderCountdown <= 0.0f)
	{
		LastRungCall = Opening;
		PhoneReminderCountdown = 40.0f;
		const FUODialogueNode* Node = Phone->FindNode(Opening);
		const FText Caller = Node ? Node->Speaker : FText::GetEmpty();
		ShowMessage(
			FText::FromString(TEXT("YOUR PHONE IS RINGING")),
			FText::Format(
				FText::FromString(bUsingGamepad ? TEXT("{0}. Press up on the D-pad to answer.") : TEXT("{0}. Press P to answer.")),
				Caller),
			7.0f);
	}
}

AUOHUD* AUOPlayerController::GetUOHUD() const
{
	return Cast<AUOHUD>(GetHUD());
}

void AUOPlayerController::ShowMenuInternal(bool bPauseMode)
{
	AUOHUD* HUD = GetUOHUD();
	if (!HUD)
	{
		return;
	}

	if (IsInDialogue())
	{
		EndDialogue();
	}
	if (bCaseFileOpen)
	{
		CloseCaseFile();
	}
	if (bMissionResultOpen)
	{
		CloseMissionResult();
	}

	bMenuOpen = true;
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowMenu(bPauseMode, HasSaveGame());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetMenuWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	ReleasePawnInput();
}

void AUOPlayerController::ReportCover(const FText& ZoneName, float Suspicion)
{
	CoverZoneName = ZoneName;
	CoverSuspicion = Suspicion;
	CoverReportedAt = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

bool AUOPlayerController::GetCover(FText& OutZoneName, float& OutSuspicion) const
{
	// A zone reports several times a second while the detective is in it; silence means they have left.
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	if (Now - CoverReportedAt > 0.5)
	{
		return false;
	}
	OutZoneName = CoverZoneName;
	OutSuspicion = CoverSuspicion;
	return true;
}

UUOCombatComponent* AUOPlayerController::GetPlayerCombat() const
{
	// While driving, the detective's own body is the one riding along in the car.
	const APawn* Body = GetPawn();
	if (OnFootPawn)
	{
		Body = OnFootPawn;
	}
	const AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(Body);
	return PlayerCharacter ? PlayerCharacter->GetCombat() : nullptr;
}

void AUOPlayerController::HandlePlayerDowned()
{
	ExitVehicle();

	AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn());
	if (PlayerCharacter)
	{
		PlayerCharacter->HolsterWeapon();
		if (UUOCombatComponent* Combat = PlayerCharacter->GetCombat())
		{
			Combat->ResetForNewLife();
		}

		FTransform Start(FRotator::ZeroRotator, FVector(-500.0, 0.0, 120.0));
		if (const AUOGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AUOGameMode>() : nullptr)
		{
			Start = GameMode->GetPlayerStartTransform();
		}
		PlayerCharacter->TeleportTo(Start.GetLocation(), Start.Rotator(), false, true);
		SetControlRotation(Start.Rotator());
	}

	// Whoever was shooting goes back to their post, at full strength.
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
		{
			It->ResetFromState();
		}
	}

	if (UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
	{
		GameInstance->RecordDiscovery(TEXT("force_was_shot"));
	}

	// Somebody went through the detective's pockets on the way to the ambulance.
	int32 CashLost = 0;
	if (UUOGameInstance* WalletInstance = GetGameInstance<UUOGameInstance>())
	{
		CashLost = WalletInstance->GetState().Cash / 4;
		WalletInstance->GetMutableState().ModifyCash(-CashLost);
	}

	if (CashLost > 0)
	{
		ShowMessage(
			FText::FromString(TEXT("YOU WERE SHOT DOWN - BACK AT THE PRECINCT")),
			FText::FromString(FString::Printf(TEXT("Somebody shot you and you went down. Paramedics got to you in time. You are back at the 14th, patched up, and whoever did it is still out there. Your wallet is $%d lighter than it was."), CashLost)),
			10.0f);
	}
	else
	{
		ShowMessage(
			FText::FromString(TEXT("YOU WERE SHOT DOWN - BACK AT THE PRECINCT")),
			FText::FromString(TEXT("Somebody shot you and you went down. Paramedics got to you in time. You are back at the 14th, patched up, and whoever did it is still out there.")),
			10.0f);
	}

	// Keep that on screen: a phone ringing or a call ending must not hide why the detective is suddenly somewhere else.
	MessageLockedUntil = GetWorld() ? GetWorld()->GetTimeSeconds() + 9.0 : 0.0;
}

void AUOPlayerController::UpdateInputDevice()
{
	// Whichever device was touched most recently decides how prompts are worded.
	static const FKey PadButtons[] =
	{
		EKeys::Gamepad_FaceButton_Bottom, EKeys::Gamepad_FaceButton_Right, EKeys::Gamepad_FaceButton_Left, EKeys::Gamepad_FaceButton_Top,
		EKeys::Gamepad_LeftShoulder, EKeys::Gamepad_RightShoulder, EKeys::Gamepad_Special_Left, EKeys::Gamepad_Special_Right,
		EKeys::Gamepad_LeftThumbstick, EKeys::Gamepad_RightThumbstick,
		EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Left, EKeys::Gamepad_DPad_Right
	};
	static const FKey PadAxes[] =
	{
		EKeys::Gamepad_LeftX, EKeys::Gamepad_LeftY, EKeys::Gamepad_RightX, EKeys::Gamepad_RightY,
		EKeys::Gamepad_LeftTriggerAxis, EKeys::Gamepad_RightTriggerAxis
	};
	static const FKey DeskKeys[] =
	{
		EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::E, EKeys::SpaceBar, EKeys::LeftShift, EKeys::LeftControl, EKeys::C,
		EKeys::Tab, EKeys::Escape, EKeys::Up, EKeys::Down, EKeys::Left, EKeys::Right, EKeys::LeftMouseButton, EKeys::RightMouseButton
	};

	for (const FKey& Key : PadButtons)
	{
		if (IsInputKeyDown(Key))
		{
			bUsingGamepad = true;
			return;
		}
	}
	for (const FKey& Key : PadAxes)
	{
		if (FMath::Abs(GetInputAnalogKeyState(Key)) > 0.35f)
		{
			bUsingGamepad = true;
			return;
		}
	}
	for (const FKey& Key : DeskKeys)
	{
		if (IsInputKeyDown(Key))
		{
			bUsingGamepad = false;
			return;
		}
	}
}

void AUOPlayerController::EnterVehicle(AUOVehicle* Vehicle)
{
	APawn* Body = GetPawn();
	if (!Vehicle || DrivenVehicle || !Body || Body == Vehicle || IsModalOpen())
	{
		return;
	}

	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(Body))
	{
		PlayerCharacter->ResetInputState();
		PlayerCharacter->HolsterWeapon();
	}

	OnFootPawn = Body;
	DrivenVehicle = Vehicle;

	Body->SetActorEnableCollision(false);
	Body->SetActorHiddenInGame(true);
	Body->AttachToActor(Vehicle, FAttachmentTransformRules::KeepWorldTransform);

	Possess(Vehicle);
	UE_LOG(LogUnderOath, Log, TEXT("Entered a vehicle."));

	// The police car carries spare ammunition and taser cartridges in the trunk.
	if (Vehicle->IsPoliceCar())
	{
		if (UUOCombatComponent* TrunkCombat = GetPlayerCombat())
		{
			TrunkCombat->Restock();
		}
	}

	ShowMessage(
		FText::FromString(TEXT("DRIVING")),
		FText::FromString(bUsingGamepad
			? TEXT("RT  accelerate          LT  brake and reverse\nLeft stick  steer          A  handbrake\nX or Y  get out")
			: TEXT("W  accelerate          S  brake and reverse\nA and D  steer          Space  handbrake\nE  get out")),
		7.0f);
}

void AUOPlayerController::ExitVehicle()
{
	AUOVehicle* Vehicle = DrivenVehicle;
	APawn* Body = OnFootPawn;
	if (!Vehicle || !Body)
	{
		DrivenVehicle = nullptr;
		OnFootPawn = nullptr;
		return;
	}

	Vehicle->StopDead();

	// Step out on the driver's side; fall back to the other side, then the roof.
	const FVector CarLocation = Vehicle->GetActorLocation();
	const FRotator CarRotation(0.0, Vehicle->GetActorRotation().Yaw, 0.0);
	const FVector Right = CarRotation.RotateVector(FVector::RightVector);
	const FVector Candidates[] =
	{
		CarLocation - Right * 210.0 + FVector(0.0, 0.0, 40.0),
		CarLocation + Right * 210.0 + FVector(0.0, 0.0, 40.0),
		CarLocation + FVector(0.0, 0.0, 260.0)
	};

	DrivenVehicle = nullptr;
	OnFootPawn = nullptr;

	Body->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Body->SetActorEnableCollision(true);

	bool bPlaced = false;
	for (const FVector& Candidate : Candidates)
	{
		if (Body->TeleportTo(Candidate, CarRotation, false, false))
		{
			bPlaced = true;
			break;
		}
	}
	if (!bPlaced)
	{
		Body->TeleportTo(Candidates[2], CarRotation, false, true);
	}

	Body->SetActorHiddenInGame(false);
	Possess(Body);
	SetControlRotation(CarRotation);

	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(Body))
	{
		PlayerCharacter->ResetInputState();
		PlayerCharacter->BlockInteractBriefly();
	}
	UE_LOG(LogUnderOath, Log, TEXT("Left the vehicle."));
}

void AUOPlayerController::ReleasePawnInput()
{
	if (DrivenVehicle)
	{
		DrivenVehicle->ClearInput();
	}
	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->ResetInputState();
	}
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}
}

bool AUOPlayerController::StartDialogue(FName DialogueId)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance || IsModalOpen())
	{
		return false;
	}

	const UUODialogueLibrary* Library = GameInstance->GetSubsystem<UUODialogueLibrary>();
	const FUODialogue* Dialogue = Library ? Library->FindDialogue(DialogueId) : nullptr;
	if (!Dialogue)
	{
		UE_LOG(LogUnderOath, Warning, TEXT("Dialogue \"%s\" was not found in the library."), *DialogueId.ToString());
		return false;
	}

	ActiveDialogue = Dialogue;
	HideMessage();
	HUD->SetPrompt(FText::GetEmpty());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetDialogueWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	ReleasePawnInput();

	PresentDialogueNode(Dialogue->ResolveStart(GameInstance->GetState()));
	return true;
}

void AUOPlayerController::PresentDialogueNode(FName NodeId)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const FUODialogueNode* Node = ActiveDialogue ? ActiveDialogue->FindNode(NodeId) : nullptr;
	if (!HUD || !GameInstance || !Node)
	{
		EndDialogue();
		return;
	}

	ActiveDialogueNode = NodeId;
	FUOStateEffect::ApplyAll(Node->Effects, GameInstance->GetMutableState());

	VisibleChoiceIndices.Reset();
	TArray<FText> Responses;
	for (int32 Index = 0; Index < Node->Choices.Num(); ++Index)
	{
		const FUODialogueChoice& Choice = Node->Choices[Index];
		if (FUOStateCondition::AllPass(Choice.Conditions, GameInstance->GetState()))
		{
			VisibleChoiceIndices.Add(Index);
			Responses.Add(Choice.Text);
		}
	}

	if (Responses.Num() == 0)
	{
		Responses.Add(FText::FromString(Node->Next.IsNone() ? TEXT("Leave") : TEXT("Continue")));
	}

	HUD->ShowDialogue(Node->Speaker, Node->Text, Responses);
}

void AUOPlayerController::SelectDialogueResponse(int32 VisibleIndex)
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const FUODialogueNode* Node = ActiveDialogue ? ActiveDialogue->FindNode(ActiveDialogueNode) : nullptr;
	if (!GameInstance || !Node)
	{
		EndDialogue();
		return;
	}

	// No selectable choices: the single response on screen is Continue or Leave.
	if (VisibleChoiceIndices.Num() == 0)
	{
		PresentDialogueNode(Node->Next);
		return;
	}

	if (!VisibleChoiceIndices.IsValidIndex(VisibleIndex))
	{
		return;
	}

	// Copy what is needed first: presenting the next node rebuilds the list.
	const FUODialogueChoice& Choice = Node->Choices[VisibleChoiceIndices[VisibleIndex]];
	const FName NextNode = Choice.Next;
	FUOStateEffect::ApplyAll(Choice.Effects, GameInstance->GetMutableState());
	PresentDialogueNode(NextNode);
}

void AUOPlayerController::EndDialogue()
{
	if (!ActiveDialogue)
	{
		return;
	}

	ActiveDialogue = nullptr;
	ActiveDialogueNode = NAME_None;
	VisibleChoiceIndices.Reset();

	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideDialogue();
	}

	RestoreGameInput();
}

void AUOPlayerController::RestoreGameInput()
{
	if (bMenuOpen)
	{
		return;
	}

	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}
	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		PlayerCharacter->BlockInteractBriefly();
	}
}

void AUOPlayerController::OpenCaseFile()
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance || IsModalOpen())
	{
		return;
	}

	const FUOPersistentState& State = GameInstance->GetState();

	TArray<FUOCaseView> CaseViews;
	if (const UUOCaseLibrary* Library = GameInstance->GetSubsystem<UUOCaseLibrary>())
	{
		for (const FUOCaseDef& CaseDef : Library->GetCases())
		{
			if (!FUOStateCondition::AllPass(CaseDef.Conditions, State))
			{
				continue;
			}

			FUOCaseView View;
			View.Title = CaseDef.Title;
			View.Summary = CaseDef.Summary;
			View.TotalEvidence = CaseDef.Evidence.Num();
			for (const FUOEvidenceDef& Item : CaseDef.Evidence)
			{
				if (State.HasEvidence(Item.Id))
				{
					FUOEvidenceView ItemView;
					ItemView.Name = Item.Name;
					ItemView.Description = Item.Description;
					View.Collected.Add(ItemView);
				}
			}
			CaseViews.Add(View);
		}
	}

	static const TCHAR* StatLabels[] =
	{
		TEXT("Police Integrity"),
		TEXT("Criminal Influence"),
		TEXT("Department Trust"),
		TEXT("Public Reputation"),
		TEXT("Internal Affairs Suspicion"),
		TEXT("Undercover Trust"),
		TEXT("Partner Loyalty"),
		TEXT("Witness Confidence")
	};
	static_assert(UE_ARRAY_COUNT(StatLabels) == static_cast<int32>(EUOReputationStat::Count), "Keep the label table in step with EUOReputationStat.");

	TArray<FUOStatView> StatViews;
	const int32 StatCount = static_cast<int32>(EUOReputationStat::Count);
	for (int32 Index = 0; Index < StatCount; ++Index)
	{
		FUOStatView StatView;
		StatView.Label = FText::FromString(StatLabels[Index]);
		StatView.Value = State.GetReputation(static_cast<EUOReputationStat>(Index));
		StatViews.Add(StatView);
	}

	TArray<FUOOrgView> OrgViews;
	if (const UUOOrganizationLibrary* OrgLibrary = GameInstance->GetSubsystem<UUOOrganizationLibrary>())
	{
		for (const FUOOrganizationDef& Org : OrgLibrary->GetOrganizations())
		{
			if (!Org.IsKnown(State))
			{
				continue;
			}
			FUOOrgView OrgView;
			OrgView.Name = Org.Name;
			OrgView.Kind = Org.Kind;
			const int32 OrgPressure = State.GetOrgPressure(Org.Id);
			if (Org.IsGang() && OrgPressure > 0)
			{
				OrgView.Kind = FText::FromString(FString::Printf(TEXT("%s. Police pressure %d of 100: %s"),
					*Org.Kind.ToString(), OrgPressure, FUOFactionRules::StatusLabel(FUOFactionRules::StatusFor(OrgPressure))));
			}
			OrgView.Leader = Org.Leader;
			OrgView.Business = Org.Business;
			OrgView.Territory = Org.Territory;
			OrgView.Trust = State.GetOrgTrust(Org.Id);
			OrgViews.Add(OrgView);
		}
	}

	bCaseFileOpen = true;
	HideMessage();
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowCaseFile(CaseViews, StatViews, OrgViews, State.DecisionHistory.Num());

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetCaseFileWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	ReleasePawnInput();
}

void AUOPlayerController::CloseCaseFile()
{
	if (!bCaseFileOpen)
	{
		return;
	}

	bCaseFileOpen = false;
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideCaseFile();
	}
	RestoreGameInput();
}

void AUOPlayerController::RefreshWorldFromState()
{
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AUOEvidenceActor> It(World); It; ++It)
		{
			It->RefreshFromState();
		}
		for (TActorIterator<AUOSuspectCharacter> It(World); It; ++It)
		{
			It->ResetFromState();
		}
		for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
		{
			It->ResetFromState();
		}
	}

	// A new game or a load starts healthy, with the weapon away, looking like whoever was chosen.
	if (AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		if (const UUOGameInstance* ProfileSource = GetGameInstance<UUOGameInstance>())
		{
			PlayerCharacter->ApplyProfile(ProfileSource->GetState().Profile);
		}
		PlayerCharacter->HolsterWeapon();
		if (UUOCombatComponent* Combat = PlayerCharacter->GetCombat())
		{
			Combat->ResetForNewLife();
		}
	}
}

void AUOPlayerController::OpenMainMenu()
{
	ExitVehicle();
	ShowMenuInternal(false);
}

void AUOPlayerController::OpenPauseMenu()
{
	if (!bMenuOpen)
	{
		ShowMenuInternal(true);
	}
}

void AUOPlayerController::CloseMenu()
{
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideMenu();
	}

	bMenuOpen = false;
	SetInputMode(FInputModeGameOnly());
	bShowMouseCursor = false;

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}

	UpdateMissions(true);
}

void AUOPlayerController::StartNewGame()
{
	StartAtMission(0);
}

void AUOPlayerController::GetMissionTitles(TArray<FText>& OutTitles) const
{
	OutTitles.Reset();
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const UUOMissionLibrary* Library = GameInstance ? GameInstance->GetSubsystem<UUOMissionLibrary>() : nullptr;
	if (Library)
	{
		for (const FUOMissionDef& Mission : Library->GetMissions())
		{
			OutTitles.Add(Mission.Title);
		}
	}
}

void AUOPlayerController::StartAtMission(int32 MissionIndex)
{
	ExitVehicle();

	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	FText SkippedTo;

	if (GameInstance)
	{
		GameInstance->StartNewGame();

		const UUOMissionLibrary* Library = GameInstance->GetSubsystem<UUOMissionLibrary>();
		if (Library && MissionIndex > 0)
		{
			const TArray<FUOMissionDef>& Missions = Library->GetMissions();
			const int32 SkipCount = FMath::Min(MissionIndex, Missions.Num());
			for (int32 Index = 0; Index < SkipCount; ++Index)
			{
				const FUOMissionDef& Skipped = Missions[Index];
				FUOStateEffect::ApplyAll(Skipped.SkipEffects, GameInstance->GetMutableState());

				FUOMissionResult Result;
				Result.MissionId = Skipped.Id;
				Result.Grade = TEXT("-");
				GameInstance->GetMutableState().CompleteMission(Result);
			}
			if (Missions.IsValidIndex(MissionIndex))
			{
				SkippedTo = Missions[MissionIndex].Title;
			}
			UE_LOG(LogUnderOath, Log, TEXT("New game started at mission index %d (%d missions skipped)."), MissionIndex, SkipCount);
		}
	}

	FTransform Start(FRotator::ZeroRotator, FVector(0.0, 0.0, 120.0));
	if (const AUOGameMode* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode<AUOGameMode>() : nullptr)
	{
		Start = GameMode->GetPlayerStartTransform();
	}

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->TeleportTo(Start.GetLocation(), Start.Rotator(), false, true);
	}
	SetControlRotation(Start.Rotator());
	RefreshWorldFromState();

	CloseMenu();

	if (MissionIndex > 0)
	{
		ShowMessage(
			FText::Format(FText::FromString(TEXT("JUMPED TO: {0}")), SkippedTo.ToUpper()),
			FText::FromString(TEXT("Earlier missions were filled in as a by-the-book play-through. Follow the objective list.")),
			9.0f);
	}
	else
	{
		ShowMessage(
			FText::FromString(TEXT("BLACKRIDGE POLICE DEPARTMENT - 14TH PRECINCT")),
			FText::FromString(TEXT("First day on the Organized Crime Task Force. Head inside and follow the objective list. Press E or X to interact.")),
			10.0f);
	}
}

bool AUOPlayerController::ContinueGame()
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return GameInstance && LoadGameFromSlot(GameInstance->FindMostRecentSlot());
}

bool AUOPlayerController::LoadGameFromSlot(int32 SlotIndex)
{
	ExitVehicle();

	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!GameInstance)
	{
		return false;
	}

	FTransform PlayerTransform;
	FRotator SavedControlRotation;
	if (!GameInstance->LoadFromSlot(SlotIndex, PlayerTransform, SavedControlRotation))
	{
		return false;
	}

	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->TeleportTo(PlayerTransform.GetLocation(), PlayerTransform.Rotator(), false, true);
	}
	SetControlRotation(SavedControlRotation);
	RefreshWorldFromState();

	CloseMenu();
	return true;
}

bool AUOPlayerController::SaveCurrentGame(int32 SlotIndex)
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* ControlledPawn = GetPawn();
	if (!GameInstance || !ControlledPawn)
	{
		return false;
	}

	// One line for the load screen: where the player is in the story.
	const FUOPersistentState& State = GameInstance->GetState();
	FString Summary = TEXT("All available missions complete");
	if (const UUOMissionLibrary* Library = GameInstance->GetSubsystem<UUOMissionLibrary>())
	{
		if (const FUOMissionDef* Active = Library->FindActiveMission(State))
		{
			Summary = Active->Title.ToString();
		}
	}
	Summary += FString::Printf(TEXT("  (%d missions complete)"), State.CompletedMissions.Num());

	return GameInstance->SaveToSlot(SlotIndex, ControlledPawn->GetActorTransform(), GetControlRotation(), Summary);
}

bool AUOPlayerController::HasSaveGame() const
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	return GameInstance && GameInstance->HasSaveGame();
}

void AUOPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AUOPlayerController::ShowMessage(const FText& Title, const FText& Body, float Duration)
{
	// Some messages must be read: nothing else may push them off the screen.
	if (GetWorld() && GetWorld()->GetTimeSeconds() < MessageLockedUntil)
	{
		return;
	}

	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->ShowMessage(Title, Body);
	}
	else
	{
		UE_LOG(LogUnderOath, Warning, TEXT("ShowMessage: no HUD to show '%s' on."), *Title.ToString());
	}

	GetWorldTimerManager().ClearTimer(MessageTimer);
	if (Duration > 0.0f)
	{
		GetWorldTimerManager().SetTimer(MessageTimer, this, &AUOPlayerController::HideMessage, Duration, false);
	}
}

void AUOPlayerController::HideMessage()
{
	GetWorldTimerManager().ClearTimer(MessageTimer);
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideMessage();
	}
}

void AUOPlayerController::RefreshPrompt()
{
	AUOHUD* HUD = GetUOHUD();
	if (!HUD)
	{
		return;
	}

	FText PromptText;
	if (DrivenVehicle)
	{
		// The format text must be a literal, so the two wordings are two calls.
		const int32 Mph = DrivenVehicle->GetSpeedMph();
		if (DrivenVehicle->IsSirenOn())
		{
			PromptText = FText::FromString(bUsingGamepad
				? FString::Printf(TEXT("%d mph      SIREN ON  [RB] off      [LB] Computer      [X] Get out      [A] Handbrake"), Mph)
				: FString::Printf(TEXT("%d mph      SIREN ON  [H] off      [C] Computer      [E] Get out      [Space] Handbrake"), Mph));
		}
		else if (DrivenVehicle->IsPoliceCar())
		{
			PromptText = FText::FromString(bUsingGamepad
				? FString::Printf(TEXT("%d mph      [RB] Siren      [LB] Computer      [X] Get out      [A] Handbrake"), Mph)
				: FString::Printf(TEXT("%d mph      [H] Siren      [C] Computer      [E] Get out      [Space] Handbrake"), Mph));
		}
		else
		{
			PromptText = FText::FromString(bUsingGamepad
				? FString::Printf(TEXT("%d mph      [X] Get out      [A] Handbrake"), Mph)
				: FString::Printf(TEXT("%d mph      [E] Get out      [Space] Handbrake"), Mph));
		}
	}
	else if (const AUOPlayerCharacter* PlayerCharacter = Cast<AUOPlayerCharacter>(GetPawn()))
	{
		if (const UUOInteractionComponent* Interaction = PlayerCharacter->GetInteractionComponent())
		{
			const FText Verb = Interaction->GetFocusedPrompt();
			if (!Verb.IsEmpty())
			{
				PromptText = FText::Format(FText::FromString(bUsingGamepad ? TEXT("[X]  {0}") : TEXT("[E]  {0}")), Verb);
			}
		}
	}
	HUD->SetPrompt(PromptText);
}

void AUOPlayerController::UpdateMissions(bool bForce)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const UUOMissionLibrary* Library = GameInstance ? GameInstance->GetSubsystem<UUOMissionLibrary>() : nullptr;
	if (!HUD || !Library)
	{
		return;
	}

	const FUOPersistentState& State = GameInstance->GetState();
	const FUOMissionDef* Active = Library->FindActiveMission(State);

	if (Active && Active->AreRequiredObjectivesComplete(State))
	{
		CompleteMission(*Active);
		return;
	}

	UpdateWaypoint(Active);

	FString Text;
	if (Active)
	{
		Text = Active->Title.ToString().ToUpper();
		for (const FUOObjectiveDef& Objective : Active->Objectives)
		{
			const bool bDone = Objective.IsComplete(State);
			Text += FString::Printf(TEXT("\n%s %s%s"),
				bDone ? TEXT("[x]") : TEXT("[  ]"),
				*Objective.Text.ToString(),
				Objective.bOptional ? TEXT("  (optional)") : TEXT(""));
		}
	}
	else
	{
		Text = TEXT("No active assignment. You have reached the end of the story in this build.");
	}

	if (bForce || Text != LastObjectiveText)
	{
		LastObjectiveText = Text;
		HUD->SetObjective(FText::FromString(Text));
	}
}

namespace
{
	/** What an objective is still waiting for: a discovery flag or a piece of evidence. */
	struct FWaypointNeed
	{
		bool bEvidence = false;
		FName Id;
	};

	bool WaypointEffectsProvide(const TArray<FUOStateEffect>& Effects, const FWaypointNeed& Need)
	{
		for (const FUOStateEffect& Effect : Effects)
		{
			const bool bRightKind = Need.bEvidence ? Effect.Type == EUOEffectType::Evidence : Effect.Type == EUOEffectType::Discovery;
			if (bRightKind && Effect.Id == Need.Id)
			{
				return true;
			}
		}
		return false;
	}

	/** True if any line or reply in the conversation can produce what is needed. */
	bool WaypointDialogueProvides(const UUODialogueLibrary* Library, FName DialogueId, const TArray<FWaypointNeed>& Needs)
	{
		const FUODialogue* Dialogue = (Library && !DialogueId.IsNone()) ? Library->FindDialogue(DialogueId) : nullptr;
		if (!Dialogue)
		{
			return false;
		}

		for (const TPair<FName, FUODialogueNode>& Pair : Dialogue->Nodes)
		{
			for (const FWaypointNeed& Need : Needs)
			{
				if (WaypointEffectsProvide(Pair.Value.Effects, Need))
				{
					return true;
				}
				for (const FUODialogueChoice& Choice : Pair.Value.Choices)
				{
					if (WaypointEffectsProvide(Choice.Effects, Need))
					{
						return true;
					}
				}
			}
		}
		return false;
	}
}

bool AUOPlayerController::GetWaypoint(FVector& OutLocation, FText& OutLabel) const
{
	OutLocation = WaypointLocation;
	OutLabel = WaypointLabel;
	return bHasWaypoint;
}

void AUOPlayerController::UpdateWaypoint(const FUOMissionDef* Active)
{
	bHasWaypoint = false;

	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* ControlledPawn = GetPawn();
	UWorld* World = GetWorld();

	if (Active && GameInstance && ControlledPawn && World)
	{
		const FUOPersistentState& State = GameInstance->GetState();
		const UUODialogueLibrary* Dialogues = GameInstance->GetSubsystem<UUODialogueLibrary>();

		// The first unfinished objective, required ones before optional ones.
		const FUOObjectiveDef* Current = nullptr;
		for (int32 Pass = 0; Pass < 2 && !Current; ++Pass)
		{
			for (const FUOObjectiveDef& Objective : Active->Objectives)
			{
				if (Objective.bOptional == (Pass == 1) && !Objective.IsComplete(State))
				{
					Current = &Objective;
					break;
				}
			}
		}

		TArray<FWaypointNeed> Needs;
		if (Current)
		{
			for (const FUOStateCondition& Condition : Current->Complete)
			{
				if (Condition.Evaluate(State))
				{
					continue;
				}
				if (Condition.Type == EUOConditionType::Discovery || Condition.Type == EUOConditionType::Evidence)
				{
					FWaypointNeed Need;
					Need.bEvidence = Condition.Type == EUOConditionType::Evidence;
					Need.Id = Condition.Id;
					Needs.Add(Need);
				}
			}
		}

		if (Needs.Num() > 0)
		{
			const FVector PlayerLocation = ControlledPawn->GetActorLocation();
			double BestDistance = TNumericLimits<double>::Max();

			const auto Consider = [&](const FVector& Location, const FText& Label)
			{
				const double Distance = FVector::DistSquared2D(Location, PlayerLocation);
				if (Distance < BestDistance)
				{
					BestDistance = Distance;
					bHasWaypoint = true;
					WaypointLocation = Location;
					WaypointLabel = Label;
				}
			};

			// People, props and evidence that are in the scene right now.
			for (TActorIterator<AUOInteractableActor> It(World); It; ++It)
			{
				const AUOInteractableActor* Actor = *It;
				if (!Actor->IsPresent())
				{
					continue;
				}

				const AUOEvidenceActor* EvidenceActor = Cast<AUOEvidenceActor>(Actor);
				bool bMatches = false;
				for (const FWaypointNeed& Need : Needs)
				{
					if (Need.bEvidence ? (EvidenceActor && EvidenceActor->EvidenceId == Need.Id) : (!Actor->DiscoveryId.IsNone() && Actor->DiscoveryId == Need.Id))
					{
						bMatches = true;
						break;
					}
				}
				if (!bMatches && !EvidenceActor)
				{
					bMatches = WaypointDialogueProvides(Dialogues, Actor->DialogueId, Needs);
				}

				if (bMatches)
				{
					Consider(Actor->GetActorLocation(), EvidenceActor ? FText::FromString(TEXT("Evidence")) : Actor->Prompt);
				}
			}

			// Someone to chase. Hunters are left out: they come to you.
			for (TActorIterator<AUOSuspectCharacter> It(World); It; ++It)
			{
				const AUOSuspectCharacter* Suspect = *It;
				const EUOSuspectState SuspectState = Suspect->GetSuspectState();
				if (Suspect->bHuntsPlayer || SuspectState == EUOSuspectState::Dormant || SuspectState == EUOSuspectState::Gone)
				{
					continue;
				}

				bool bMatches = WaypointDialogueProvides(Dialogues, Suspect->CaughtDialogueId, Needs);
				for (const FWaypointNeed& Need : Needs)
				{
					if (!Need.bEvidence && (Need.Id == Suspect->CaughtDiscovery || Need.Id == Suspect->ResolvedDiscovery || Need.Id == Suspect->EscapedDiscovery))
					{
						bMatches = true;
						break;
					}
				}

				if (bMatches)
				{
					Consider(Suspect->GetActorLocation(), FText::FromString(FString::Printf(TEXT("Catch %s"), *Suspect->DisplayName.ToString())));
				}
			}
		}
	}

	// The beacon: a tall thin pillar that starts above head height, so it marks
	// the spot from across the map without hiding the person standing there.
	if (bHasWaypoint && !WaypointBeacon && World)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		WaypointBeacon = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform::Identity, Params);
		UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (WaypointBeacon && Cube)
		{
			UStaticMeshComponent* Component = WaypointBeacon->GetStaticMeshComponent();
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetStaticMesh(Cube);
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetCastShadow(false);
			WaypointBeacon->SetActorScale3D(FVector(0.3, 0.3, 50.0));
			UOPlaceholderMaterial::Tint(Component, FLinearColor(1.0f, 0.75f, 0.05f));
		}
	}

	if (WaypointBeacon)
	{
		WaypointBeacon->SetActorHiddenInGame(!bHasWaypoint);
		if (bHasWaypoint)
		{
			WaypointBeacon->SetActorLocation(FVector(WaypointLocation.X, WaypointLocation.Y, 2850.0));
		}
	}
}

void AUOPlayerController::CompleteMission(const FUOMissionDef& Mission)
{
	AUOHUD* HUD = GetUOHUD();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!HUD || !GameInstance)
	{
		return;
	}

	// Score first: the rating reflects the state the mission was finished in.
	const FUOMissionScore Score = Mission.Score(GameInstance->GetState());

	FUOMissionResult Stored;
	Stored.MissionId = Mission.Id;
	Stored.Earned = Score.Earned;
	Stored.Total = Score.Total;
	Stored.Grade = Score.Grade;
	if (!GameInstance->GetMutableState().CompleteMission(Stored))
	{
		return;
	}
	FUOStateEffect::ApplyAll(Mission.OnComplete, GameInstance->GetMutableState());

	// Payday: the department pays the same whatever the grade.
	GameInstance->GetMutableState().ModifyCash(FUOPersistentState::MissionPay());

	// The last mission marks the campaign complete. The ending is worked out once,
	// from the whole state, and stored so a reload shows the same one.
	if (GameInstance->GetState().HasDiscovery(TEXT("campaign_complete")) && GameInstance->GetState().GetChoice(TEXT("Campaign_Ending")).IsNone())
	{
		const UUOEndingLibrary* EndingLibrary = GameInstance->GetSubsystem<UUOEndingLibrary>();
		if (const FUOEndingDef* Ending = EndingLibrary ? EndingLibrary->ChooseEnding(GameInstance->GetState()) : nullptr)
		{
			GameInstance->GetMutableState().RecordDecision(Mission.Id, TEXT("Campaign_Ending"), Ending->Id);
			bEndingPending = true;
			UE_LOG(LogUnderOath, Log, TEXT("Campaign ending: %s"), *Ending->Id.ToString());
		}
	}

	UE_LOG(LogUnderOath, Log, TEXT("Mission %s complete: grade %s (%d of %d), %d conduct flags."),
		*Mission.Id.ToString(), *Score.Grade, Score.Earned, Score.Total, Score.ConductFlags.Num());

	FUOMissionResultView View;
	View.Title = Mission.Title;
	View.Grade = Score.Grade;
	View.Earned = Score.Earned;
	View.Total = Score.Total;
	View.ConductFlags = Score.ConductFlags;
	View.bSaved = SaveCurrentGame(UUOGameInstance::AutoSlotIndex);

	int32 PerformanceIndex = 0;
	for (const FUORatingLineDef& Line : Mission.Rating)
	{
		if (Line.bConduct)
		{
			continue;
		}
		FUOResultLineView LineView;
		LineView.Label = Line.Label;
		LineView.Points = Line.Points;
		LineView.bEarned = Score.PerformanceEarned.IsValidIndex(PerformanceIndex) && Score.PerformanceEarned[PerformanceIndex];
		View.Performance.Add(LineView);
		++PerformanceIndex;
	}

	bMissionResultOpen = true;
	HideMessage();
	HUD->SetPrompt(FText::GetEmpty());
	HUD->ShowMissionResult(View);

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(HUD->GetMissionResultWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	ReleasePawnInput();
}

void AUOPlayerController::CloseMissionResult()
{
	if (!bMissionResultOpen)
	{
		return;
	}

	// After the last mission's review, the same screen turns into the ending.
	// It stays open; the next press closes it.
	if (bEndingPending)
	{
		bEndingPending = false;
		const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
		const UUOEndingLibrary* EndingLibrary = GameInstance ? GameInstance->GetSubsystem<UUOEndingLibrary>() : nullptr;
		const FUOEndingDef* Ending = EndingLibrary ? EndingLibrary->FindEnding(GameInstance->GetState().GetChoice(TEXT("Campaign_Ending"))) : nullptr;
		AUOHUD* EndingHUD = GetUOHUD();
		if (Ending && EndingHUD)
		{
			const FUOPersistentState& State = GameInstance->GetState();
			const FUOCareerSummary Career = FUOCareerSummary::Build(State);

			FUOEndingView View;
			View.Title = Ending->Title;
			View.Outcome = Ending->Outcome;
			View.Text = Ending->Text;
			View.DetectiveName = Career.DetectiveName;
			View.CareerGrade = Career.CareerGrade;

			View.Stats.Add(FText::FromString(FString::Printf(TEXT("Missions completed: %d      Rated: %d      Points: %d of %d"),
				Career.MissionsCompleted, Career.MissionsRated, Career.PointsEarned, Career.PointsPossible)));
			View.Stats.Add(FText::FromString(FString::Printf(TEXT("Police Integrity %d      Department Trust %d      Public Reputation %d"),
				State.GetReputation(EUOReputationStat::PoliceIntegrity), State.GetReputation(EUOReputationStat::DepartmentTrust), State.GetReputation(EUOReputationStat::PublicReputation))));
			View.Stats.Add(FText::FromString(FString::Printf(TEXT("Criminal Influence %d      Internal Affairs Suspicion %d      Partner Loyalty %d"),
				State.GetReputation(EUOReputationStat::CriminalInfluence), State.GetReputation(EUOReputationStat::InternalAffairsSuspicion), State.GetReputation(EUOReputationStat::PartnerLoyalty))));
			for (const FString& Line : Career.Commendations)
			{
				View.Commendations.Add(FText::FromString(Line));
			}
			for (const FString& Line : Career.Marks)
			{
				View.Marks.Add(FText::FromString(Line));
			}

			EndingHUD->ShowEnding(View);
			return;
		}
	}

	bMissionResultOpen = false;
	if (AUOHUD* HUD = GetUOHUD())
	{
		HUD->HideMissionResult();
	}
	RestoreGameInput();
	UpdateMissions(true);
}
