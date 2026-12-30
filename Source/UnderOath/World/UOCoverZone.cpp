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

float FUOCoverMath::SuspicionRate(bool bWeaponDrawn, bool bAiming, bool bSprinting, bool bInPoliceCar)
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
	// Doing none of those: suspicion drains.
	return Rate > 0.0f ? Rate : -5.0f;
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
		return;
	}

	const UUOCombatComponent* Combat = PlayerController->GetPlayerCombat();
	const AUOPlayerCharacter* OnFoot = Cast<AUOPlayerCharacter>(PlayerPawn);
	const AUOVehicle* Vehicle = Cast<AUOVehicle>(PlayerPawn);

	const bool bWeaponDrawn = Combat && Combat->IsWeaponDrawn();
	const bool bAiming = Combat && Combat->IsAiming();
	const bool bSprinting = OnFoot && OnFoot->IsSprinting();
	const bool bInPoliceCar = Vehicle && Vehicle->DisplayName.ToString().Contains(TEXT("police"));

	Suspicion = FMath::Clamp(Suspicion + FUOCoverMath::SuspicionRate(bWeaponDrawn, bAiming, bSprinting, bInPoliceCar) * DeltaSeconds, 0.0f, 100.0f);
	PlayerController->ReportCover(ZoneName, Suspicion);

	if (Suspicion >= 100.0f)
	{
		Suspicion = 0.0f;
		if (!BlownDiscovery.IsNone())
		{
			GameInstance->RecordDiscovery(BlownDiscovery);
		}
		GameInstance->ModifyReputation(EUOReputationStat::UndercoverTrust, -15);
		PlayerController->ShowMessage(FText::FromString(TEXT("YOUR COVER IS BLOWN")), BlownText, 10.0f);
		UE_LOG(LogUnderOath, Log, TEXT("Cover blown in zone %s."), *ZoneName.ToString());
	}
}
