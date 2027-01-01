#include "Partner/UOPartnerCharacter.h"
#include "Combat/UOEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Core/UOGameInstance.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Figures/UOHumanFigureComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/UOInteractableActor.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"
#include "World/UOAmbientLife.h"
#include "World/UOCityBuilder.h"

namespace
{
	const float PartnerRadius = 34.0f;
	const float PartnerHalfHeight = 90.0f;
	const FVector PartnerWaitingPlace(2400.0, 0.0, -6000.0);

	const TCHAR* PartnerDistrictLine(FName District)
	{
		if (District == FName(TEXT("downtown")))   { return TEXT("\"Downtown. Every one of these towers has a Moretti signature on the permits somewhere.\""); }
		if (District == FName(TEXT("suburbs")))    { return TEXT("\"Quiet streets. That's what they pay for out here. Doesn't mean nothing happens.\""); }
		if (District == FName(TEXT("industrial"))) { return TEXT("\"Jackal country. Keep the windows up and your eyes on the side streets.\""); }
		if (District == FName(TEXT("port")))       { return TEXT("\"The docks. Half of what the task force wants is sitting in one of these boxes.\""); }
		if (District == FName(TEXT("country")))    { return TEXT("\"County line's out here somewhere. Past it we're guests, so be polite.\""); }
		if (District == FName(TEXT("chinatown")))  { return TEXT("\"Best dumplings in the city are on this street. Good people. Go easy, and buy something.\""); }
		return nullptr;
	}
}

float FUOPartnerMath::HitChance(float DistanceCm, int32 PartnerLoyalty)
{
	const float Base = FMath::Clamp(0.62f - DistanceCm / 5000.0f, 0.15f, 0.62f);
	// A partner who does not trust you is watching you as much as them.
	const float Trust = 0.7f + FMath::Clamp(PartnerLoyalty, 0, 100) / 100.0f * 0.5f;
	return FMath::Clamp(Base * Trust, 0.05f, 0.8f);
}

float FUOPartnerMath::FollowSpeed(float DistanceCm)
{
	if (DistanceCm < 260.0f)
	{
		return 0.0f;
	}
	return DistanceCm < 900.0f ? 340.0f : 640.0f;
}

AUOPartnerCharacter::AUOPartnerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	Random.Initialize(4114);

	GetCapsuleComponent()->InitCapsuleSize(PartnerRadius, PartnerHalfHeight);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 540.0, 0.0);
	Movement->MaxWalkSpeed = 340.0f;
	// This pawn has no controller; it is driven from Tick.
	Movement->bRunPhysicsWithNoController = true;

	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -PartnerHalfHeight));

	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetMesh());
	Figure->SetJacketColor(FLinearColor(0.1f, 0.32f, 0.38f));
	Figure->SetTrouserColor(FLinearColor(0.12f, 0.12f, 0.16f));
}

FText AUOPartnerCharacter::GetInteractionPrompt_Implementation() const
{
	return FText::FromString(TEXT("Talk to Mitchell"));
}

bool AUOPartnerCharacter::CanInteract_Implementation(AActor* Interactor) const
{
	return bIsOut && !bFighting;
}

void AUOPartnerCharacter::Interact_Implementation(AActor* Interactor)
{
	if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
	{
		PlayerController->StartDialogue(FName(TEXT("partner_mitchell")));
	}
}

void AUOPartnerCharacter::BeginPlay()
{
	Super::BeginPlay();
	// She starts out of sight, and must not spend the wait falling.
	bIsOut = false;
	ApplyOut();
}

void AUOPartnerCharacter::SetOut(bool bOut)
{
	if (bIsOut == bOut)
	{
		return;
	}
	bIsOut = bOut;
	ApplyOut();
}

void AUOPartnerCharacter::ApplyOut()
{
	SetActorHiddenInGame(!bIsOut);
	SetActorEnableCollision(bIsOut);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	// No movement at all while she waits, so gravity leaves her where she was put.
	Movement->SetMovementMode(bIsOut ? MOVE_Walking : MOVE_None);
	if (!bIsOut)
	{
		bFighting = false;
		SetActorLocation(PartnerWaitingPlace, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void AUOPartnerCharacter::PlaceBeside(const APawn* PlayerPawn)
{
	const FVector Base = PlayerPawn->GetActorLocation();
	const FRotator Facing(0.0, PlayerPawn->GetActorRotation().Yaw, 0.0);
	// Try her usual side, then the other, then just behind.
	const FVector Offsets[] = { FVector(-60.0, 150.0, 0.0), FVector(-60.0, -150.0, 0.0), FVector(-190.0, 0.0, 0.0) };
	for (const FVector& Offset : Offsets)
	{
		FVector Spot = Base + Facing.RotateVector(Offset);
		Spot.Z = Base.Z + 20.0;
		if (TeleportTo(Spot, Facing, false, false))
		{
			break;
		}
	}
	StuckFor = 0.0f;
	LastLocation = GetActorLocation();
}

bool AUOPartnerCharacter::IsStoryMitchellNear() const
{
	// The story puts Mitchell in particular places. Two of her in one street would be wrong.
	for (TActorIterator<AUOInteractableActor> It(GetWorld()); It; ++It)
	{
		const AUOInteractableActor* Actor = *It;
		if (Actor && !Actor->IsHidden() && Actor->Prompt.ToString().Contains(TEXT("Mitchell")) &&
			FVector::DistSquared2D(Actor->GetActorLocation(), GetActorLocation()) < FMath::Square(6000.0))
		{
			return true;
		}
	}
	return false;
}

void AUOPartnerCharacter::Remark(AUOPlayerController* PlayerController, const TCHAR* Line)
{
	if (!PlayerController || !Line || RemarkCooldown > 0.0f)
	{
		return;
	}
	RemarkCooldown = 14.0f;
	PlayerController->ShowMessage(FText::FromString(TEXT("MITCHELL")), FText::FromString(Line), 5.0f);
}

void AUOPartnerCharacter::Follow(const APawn* PlayerPawn, float DeltaSeconds)
{
	const FVector ToPlayer = PlayerPawn->GetActorLocation() - GetActorLocation();
	const float Distance = static_cast<float>(ToPlayer.Size2D());

	if (Distance > FUOPartnerMath::CatchUpRange())
	{
		PlaceBeside(PlayerPawn);
		return;
	}

	const float Speed = FUOPartnerMath::FollowSpeed(Distance);
	if (Speed <= 0.0f)
	{
		StuckFor = 0.0f;
		return;
	}

	GetCharacterMovement()->MaxWalkSpeed = Speed;
	AddMovementInput(FVector(ToPlayer.X, ToPlayer.Y, 0.0).GetSafeNormal(), 1.0f);

	// Walking into a wall for a couple of seconds means there is something in the way: step round it the easy way.
	const float Moved = static_cast<float>(FVector::Dist2D(GetActorLocation(), LastLocation));
	LastLocation = GetActorLocation();
	StuckFor = Moved < Speed * DeltaSeconds * 0.25f ? StuckFor + DeltaSeconds : 0.0f;
	if (StuckFor > 2.0f)
	{
		PlaceBeside(PlayerPawn);
	}
}

void AUOPartnerCharacter::Fight(AUOPlayerController* PlayerController, const APawn* PlayerPawn, float DeltaSeconds)
{
	UWorld* World = GetWorld();
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	if (!World || !GameInstance)
	{
		return;
	}

	// Anyone shooting, close enough and in plain view. And note anyone with their hands up.
	AUOEnemyCharacter* Target = nullptr;
	double BestRange = FMath::Square(2800.0);
	bool bAnySurrendered = false;
	for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
	{
		AUOEnemyCharacter* Enemy = *It;
		if (!Enemy)
		{
			continue;
		}
		const double Range = FVector::DistSquared(Enemy->GetActorLocation(), GetActorLocation());
		if (Enemy->GetEnemyState() == EUOEnemyState::Surrendered && Range < FMath::Square(1500.0))
		{
			bAnySurrendered = true;
		}
		if (Enemy->GetEnemyState() != EUOEnemyState::Fighting || Range >= BestRange)
		{
			continue;
		}
		FHitResult Sight;
		FCollisionQueryParams Params(FName(TEXT("UOPartnerSight")), false, this);
		Params.AddIgnoredActor(PlayerPawn);
		const FVector Eye = GetActorLocation() + FVector(0.0, 0.0, 60.0);
		if (World->LineTraceSingleByChannel(Sight, Eye, Enemy->GetActorLocation(), ECC_Visibility, Params) && Sight.GetActor() != Enemy)
		{
			continue;
		}
		BestRange = Range;
		Target = Enemy;
	}

	if (bAnySurrendered && !bSawSurrender)
	{
		Remark(PlayerController, TEXT("\"He's done. Hands are up. Cuff him, don't shoot him.\""));
	}
	bSawSurrender = bAnySurrendered;

	const bool bWasFighting = bFighting;
	bFighting = Target != nullptr;
	Figure->SetPose(bFighting ? EUOFigurePose::Aiming : EUOFigurePose::Standing);
	if (!bFighting)
	{
		return;
	}
	if (!bWasFighting)
	{
		Remark(PlayerController, TEXT("\"Contact! I'm with you. Pick your shots.\""));
	}

	// Stand and shoot.
	const FVector ToTarget = Target->GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.0, ToTarget.Rotation().Yaw, 0.0));
	ShotCooldown -= DeltaSeconds;
	if (ShotCooldown > 0.0f)
	{
		return;
	}
	ShotCooldown = Random.FRandRange(0.9f, 1.5f);

	const FVector Muzzle = GetActorLocation() + FVector(0.0, 0.0, 55.0) + GetActorForwardVector() * 60.0;
	const bool bHit = Random.FRand() < FUOPartnerMath::HitChance(static_cast<float>(ToTarget.Size()), GameInstance->GetState().GetReputation(EUOReputationStat::PartnerLoyalty));
	const FVector End = bHit ? Target->GetActorLocation() : Target->GetActorLocation() + FVector(Random.FRandRange(-90.0f, 90.0f), Random.FRandRange(-90.0f, 90.0f), Random.FRandRange(40.0f, 120.0f));
	DrawDebugLine(World, Muzzle, End, FColor(170, 230, 255), false, 0.08f, 0, 2.5f);
	AUOAmbientLife::ReportGunshot(this, GetActorLocation());
	if (bHit)
	{
		Target->TakeShot(24.0f);
	}
}

void AUOPartnerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || !GameInstance)
	{
		return;
	}

	const FUOPersistentState& State = GameInstance->GetState();
	const bool bGone = State.HasDiscovery(FName(TEXT("mitchell_dead"))) || State.HasDiscovery(FName(TEXT("mitchell_estranged")));
	if (bGone && State.IsGearOn(AlongFlag()))
	{
		// The story has taken her away. She does not ride along after that.
		GameInstance->GetMutableState().SetGear(AlongFlag(), false);
	}
	const bool bAlong = !bGone && State.IsGearOn(AlongFlag());

	RemarkCooldown = FMath::Max(RemarkCooldown - DeltaSeconds, 0.0f);
	StoryCheckCooldown -= DeltaSeconds;
	if (StoryCheckCooldown <= 0.0f)
	{
		StoryCheckCooldown = 1.0f;
		bStoryMitchellNear = bAlong && IsStoryMitchellNear();
	}

	// In the car she is in the passenger seat, which is to say not drawn.
	const bool bShouldBeOut = bAlong && !PlayerController->IsDriving() && !bStoryMitchellNear;
	if (!bShouldBeOut)
	{
		SetOut(false);
		return;
	}
	if (!bIsOut)
	{
		SetOut(true);
		PlaceBeside(PlayerPawn);
	}
	if (PlayerController->IsModalOpen())
	{
		return;
	}

	// The detective's conduct, as she sees it.
	const bool bShotSurrendered = State.HasDiscovery(FName(TEXT("force_shot_surrendered")));
	if (bShotSurrendered && !bKnewShotSurrendered)
	{
		GameInstance->ModifyReputation(EUOReputationStat::PartnerLoyalty, -4);
		RemarkCooldown = 0.0f;
		Remark(PlayerController, TEXT("\"He had his hands up. I saw it. ...I saw it, and I'm going to have to decide what I saw.\""));
	}
	bKnewShotSurrendered = bShotSurrendered;

	// Somewhere new: she has an opinion about it, once.
	const FVector Here = GetActorLocation();
	const FName District = FUOCityBuilder::DistrictAt(FVector2D(Here.X, Here.Y));
	if (District != LastDistrict)
	{
		LastDistrict = District;
		if (!DistrictsRemarked.Contains(District))
		{
			if (const TCHAR* Line = PartnerDistrictLine(District))
			{
				if (RemarkCooldown <= 0.0f)
				{
					DistrictsRemarked.Add(District);
					Remark(PlayerController, Line);
				}
			}
		}
	}

	Fight(PlayerController, PlayerPawn, DeltaSeconds);
	if (!bFighting)
	{
		Follow(PlayerPawn, DeltaSeconds);
	}
}
