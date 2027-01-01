#include "World/UOCoverZone.h"
#include "Combat/UOCombatComponent.h"
#include "Components/SceneComponent.h"
#include "Core/UOGameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"
#include "Vehicles/UOVehicle.h"

float FUOCoverMath::SuspicionRate(bool bWeaponDrawn, bool bAiming, bool bSprinting, bool bInPoliceCar, bool bRadioOn, bool bWire)
{
	float Rate = 0.0f;
	if (bAiming)
	{
		Rate += 55.0f;
	}
	else if (bWeaponDrawn)
	{
		Rate += 30.0f;
	}
	if (bSprinting)
	{
		Rate += 8.0f;
	}
	if (bInPoliceCar)
	{
		Rate += 14.0f;
	}
	if (bRadioOn && !bInPoliceCar)
	{
		// A police radio on your belt, talking.
		Rate += 7.0f;
	}
	if (Rate > 0.0f)
	{
		return bWire ? Rate + 1.5f : Rate;
	}
	// Doing none of those: suspicion drains, unless there is a wire under your shirt to fidget with.
	return bWire ? 1.5f : -5.0f;
}

AUOCoverZone::AUOCoverZone()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);
}

void AUOCoverZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || !GameInstance || PlayerController->IsModalOpen())
	{
		return;
	}

	const FUOPersistentState& State = GameInstance->GetState();
	const bool bBlown = !BlownDiscovery.IsNone() && State.HasDiscovery(BlownDiscovery);
	const bool bInside = FVector::DistSquared2D(PlayerPawn->GetActorLocation(), GetActorLocation()) <= FMath::Square(static_cast<double>(Radius));
	if (bBlown || !bInside || !FUOStateCondition::AllPass(ActiveWhen, State))
	{
		// Out of the zone, or the cover is not in use: start clean next time.
		Suspicion = 0.0f;
		bRadioWarned = false;
		return;
	}

	const UUOCombatComponent* Combat = PlayerController->GetPlayerCombat();
	const AUOPlayerCharacter* OnFoot = Cast<AUOPlayerCharacter>(PlayerPawn);
	const AUOVehicle* Vehicle = Cast<AUOVehicle>(PlayerPawn);

	const bool bWeaponDrawn = Combat && Combat->IsWeaponDrawn();
	const bool bAiming = Combat && Combat->IsAiming();
	const bool bSprinting = OnFoot && OnFoot->IsSprinting();
	const bool bInPoliceCar = Vehicle && Vehicle->IsPoliceCar();
	if (Vehicle && Vehicle->IsSirenOn())
	{
		// Arriving with the siren going ends a cover identity in a couple of seconds.
		Suspicion += 60.0f * DeltaSeconds;
	}

	const bool bRadioOn = State.IsGearOn(FName(TEXT("radio")));
	const bool bWire = State.IsGearOn(FName(TEXT("wire")));

	if (bRadioOn && !bInPoliceCar && !bRadioWarned)
	{
		bRadioWarned = true;
		PlayerController->ShowMessage(
			FText::FromString(TEXT("YOUR RADIO IS ON")),
			FText::FromString(PlayerController->IsUsingGamepad()
				? TEXT("A police radio on your belt will give you away here. Press up on the D-pad for your phone and turn it off.")
				: TEXT("A police radio on your belt will give you away here. Press P for your phone and turn it off.")),
			8.0f);
	}

	if (bWire && !WireDiscovery.IsNone() && !State.HasDiscovery(WireDiscovery))
	{
		WireSeconds += DeltaSeconds;
		if (WireSeconds >= FUOCoverMath::WireSecondsNeeded())
		{
			WireSeconds = 0.0f;
			GameInstance->RecordDiscovery(WireDiscovery);
			GameInstance->ModifyReputation(EUOReputationStat::DepartmentTrust, 4);
			PlayerController->ShowMessage(
				FText::FromString(TEXT("RECORDING SECURED")),
				FText::FromString(TEXT("The wire has half a minute of this place on tape: voices, names, a price. The department will want it. Take the wire off on your phone before somebody finds it.")),
				9.0f);
		}
	}

	Suspicion = FMath::Clamp(Suspicion + FUOCoverMath::SuspicionRate(bWeaponDrawn, bAiming, bSprinting, bInPoliceCar, bRadioOn, bWire) * DeltaSeconds, 0.0f, 100.0f);
	PlayerController->ReportCover(ZoneName, Suspicion);

	if (Suspicion >= 100.0f)
	{
		Suspicion = 0.0f;
		if (!BlownDiscovery.IsNone())
		{
			GameInstance->RecordDiscovery(BlownDiscovery);
		}
		// Found out with a wire on is worse than found out.
		GameInstance->ModifyReputation(EUOReputationStat::UndercoverTrust, bWire ? -25 : -15);
		PlayerController->ShowMessage(
			FText::FromString(bWire ? TEXT("YOUR COVER IS BLOWN - THEY FOUND THE WIRE") : TEXT("YOUR COVER IS BLOWN")),
			BlownText, 10.0f);
		UE_LOG(LogUnderOath, Log, TEXT("Cover blown in zone %s."), *ZoneName.ToString());
	}
}
