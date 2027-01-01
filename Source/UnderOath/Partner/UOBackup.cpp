#include "Partner/UOBackup.h"
#include "Combat/UOEnemyCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Core/UOGameInstance.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Figures/UOHumanFigureComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/UOInteractable.h"
#include "Kismet/GameplayStatics.h"
#include "Partner/UOPartnerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"
#include "World/UOAmbientLife.h"

namespace
{
	const float BackupRadius = 34.0f;
	const float BackupHalfHeight = 90.0f;
	const FVector BackupWaitingPlace(3000.0, 0.0, -6000.0);
	const FLinearColor BackupPatrolBlue(0.04f, 0.07f, 0.26f);
	const FLinearColor BackupSwatGrey(0.07f, 0.08f, 0.09f);
}

bool FUOBackupRules::MayRequestBackup(float SecondsSinceLast)
{
	return SecondsSinceLast >= Cooldown();
}

bool FUOBackupRules::MayRequestSwat(int32 ArmedNearby, float SecondsSinceLast)
{
	return ArmedNearby >= 2 && SecondsSinceLast >= Cooldown();
}

AUOBackupOfficer::AUOBackupOfficer()
{
	PrimaryActorTick.bCanEverTick = true;
	Random.Initialize(7331);

	GetCapsuleComponent()->InitCapsuleSize(BackupRadius, BackupHalfHeight);
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0.0, 540.0, 0.0);
	Movement->MaxWalkSpeed = 620.0f;
	// This pawn has no controller; it is driven from Tick.
	Movement->bRunPhysicsWithNoController = true;

	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -BackupHalfHeight));

	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(GetMesh());
	Figure->SetJacketColor(BackupPatrolBlue);
	Figure->SetTrouserColor(FLinearColor(0.03f, 0.04f, 0.12f));
}

void AUOBackupOfficer::BeginPlay()
{
	Super::BeginPlay();
	bOnScene = false;
	ApplyOnScene();
}

void AUOBackupOfficer::ApplyOnScene()
{
	SetActorHiddenInGame(!bOnScene);
	SetActorEnableCollision(bOnScene);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->StopMovementImmediately();
	// No movement at all while waiting, so gravity leaves them where they were put.
	Movement->SetMovementMode(bOnScene ? MOVE_Walking : MOVE_None);
	if (!bOnScene)
	{
		bBusy = false;
		SetActorLocation(BackupWaitingPlace, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

void AUOBackupOfficer::SendIn(const FVector& Arrive, const FVector& PostOffset, bool bInSwat)
{
	bSwat = bInSwat;
	Post = PostOffset;
	bOnScene = true;
	ApplyOnScene();
	Figure->SetJacketColor(bSwat ? BackupSwatGrey : BackupPatrolBlue);
	Figure->SetTrouserColor(bSwat ? BackupSwatGrey : FLinearColor(0.03f, 0.04f, 0.12f));
	Figure->SetPose(EUOFigurePose::Aiming);
	TeleportTo(Arrive, FRotator::ZeroRotator, false, true);
	LastLocation = GetActorLocation();
	StuckFor = 0.0f;
}

void AUOBackupOfficer::StandDown()
{
	if (bOnScene)
	{
		bOnScene = false;
		ApplyOnScene();
	}
}

void AUOBackupOfficer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	const AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!bOnScene || !World || !PlayerPawn || PlayerController->IsModalOpen())
	{
		return;
	}

	// Who is shooting, and who has given up.
	AUOEnemyCharacter* Shooter = nullptr;
	AUOEnemyCharacter* Prisoner = nullptr;
	double BestShooter = FMath::Square(3000.0);
	double BestPrisoner = FMath::Square(3000.0);
	for (TActorIterator<AUOEnemyCharacter> It(World); It; ++It)
	{
		AUOEnemyCharacter* Enemy = *It;
		if (!Enemy)
		{
			continue;
		}
		const double Range = FVector::DistSquared(Enemy->GetActorLocation(), GetActorLocation());
		if (Enemy->GetEnemyState() == EUOEnemyState::Surrendered && Range < BestPrisoner)
		{
			BestPrisoner = Range;
			Prisoner = Enemy;
		}
		if (Enemy->GetEnemyState() == EUOEnemyState::Fighting && Range < BestShooter)
		{
			FHitResult Sight;
			FCollisionQueryParams Params(FName(TEXT("UOBackupSight")), false, this);
			Params.AddIgnoredActor(PlayerPawn);
			const FVector Eye = GetActorLocation() + FVector(0.0, 0.0, 60.0);
			if (!World->LineTraceSingleByChannel(Sight, Eye, Enemy->GetActorLocation(), ECC_Visibility, Params) || Sight.GetActor() == Enemy)
			{
				BestShooter = Range;
				Shooter = Enemy;
			}
		}
	}
	bBusy = Shooter != nullptr || Prisoner != nullptr;

	if (Shooter)
	{
		const FVector ToTarget = Shooter->GetActorLocation() - GetActorLocation();
		SetActorRotation(FRotator(0.0, ToTarget.Rotation().Yaw, 0.0));
		ShotCooldown -= DeltaSeconds;
		if (ShotCooldown <= 0.0f)
		{
			ShotCooldown = bSwat ? Random.FRandRange(0.5f, 0.9f) : Random.FRandRange(0.9f, 1.5f);
			const bool bHit = Random.FRand() < FUOPartnerMath::HitChance(static_cast<float>(ToTarget.Size()), FUOBackupRules::Skill(bSwat));
			const FVector Muzzle = GetActorLocation() + FVector(0.0, 0.0, 55.0) + GetActorForwardVector() * 60.0;
			const FVector Impact = bHit ? Shooter->GetActorLocation() : Shooter->GetActorLocation() + FVector(Random.FRandRange(-90.0f, 90.0f), Random.FRandRange(-90.0f, 90.0f), Random.FRandRange(40.0f, 120.0f));
			DrawDebugLine(World, Muzzle, Impact, FColor(170, 230, 255), false, 0.08f, 0, 2.5f);
			AUOAmbientLife::ReportGunshot(this, GetActorLocation());
			if (bHit)
			{
				Shooter->TakeShot(bSwat ? 30.0f : 22.0f);
			}
		}
		return;
	}

	// Nobody shooting: walk up to anyone who has given up and take them in, otherwise stand by the detective.
	FVector Goal = PlayerPawn->GetActorLocation() + Post;
	float StopWithin = 120.0f;
	if (Prisoner)
	{
		Goal = Prisoner->GetActorLocation();
		StopWithin = 170.0f;
		if (FVector::Dist2D(Goal, GetActorLocation()) <= StopWithin + 30.0f)
		{
			IUOInteractable::Execute_Interact(Prisoner, this);
			return;
		}
	}

	const FVector ToGoal = Goal - GetActorLocation();
	const float Distance = static_cast<float>(ToGoal.Size2D());
	if (Distance <= StopWithin)
	{
		StuckFor = 0.0f;
		return;
	}
	AddMovementInput(FVector(ToGoal.X, ToGoal.Y, 0.0).GetSafeNormal(), 1.0f);

	// Running at a wall for two seconds, or left far behind: come round the short way.
	const float Moved = static_cast<float>(FVector::Dist2D(GetActorLocation(), LastLocation));
	LastLocation = GetActorLocation();
	StuckFor = Moved < 620.0f * DeltaSeconds * 0.25f ? StuckFor + DeltaSeconds : 0.0f;
	if (StuckFor > 2.0f || Distance > 4500.0f)
	{
		StuckFor = 0.0f;
		const FRotator Facing(0.0, PlayerPawn->GetActorRotation().Yaw, 0.0);
		FVector Spot = PlayerPawn->GetActorLocation() + Facing.RotateVector(FVector(-220.0, Post.Y, 0.0));
		Spot.Z = PlayerPawn->GetActorLocation().Z + 20.0;
		TeleportTo(Spot, Facing, false, false);
		LastLocation = GetActorLocation();
	}
}

AUOBackupManager::AUOBackupManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
}

void AUOBackupManager::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 Index = 0; Index < FUOBackupRules::SwatOfficers(); ++Index)
	{
		if (AUOBackupOfficer* Officer = World->SpawnActor<AUOBackupOfficer>(AUOBackupOfficer::StaticClass(), FTransform(BackupWaitingPlace + FVector(0.0, 200.0 * Index, 0.0)), Params))
		{
			Officers.Add(Officer);
		}
	}
}

int32 AUOBackupManager::CountArmedNear(const FVector& Where, float Range) const
{
	int32 Count = 0;
	for (TActorIterator<AUOEnemyCharacter> It(GetWorld()); It; ++It)
	{
		const AUOEnemyCharacter* Enemy = *It;
		if (Enemy && (Enemy->GetEnemyState() == EUOEnemyState::Fighting || Enemy->GetEnemyState() == EUOEnemyState::Guarding) &&
			FVector::DistSquared(Enemy->GetActorLocation(), Where) <= FMath::Square(static_cast<double>(Range)))
		{
			++Count;
		}
	}
	return Count;
}

void AUOBackupManager::Arrive(AUOPlayerController* PlayerController, const APawn* PlayerPawn)
{
	const int32 Wanted = FMath::Min(bArrivingSwat ? FUOBackupRules::SwatOfficers() : FUOBackupRules::BackupOfficers(), Officers.Num());
	const FRotator Facing(0.0, PlayerPawn->GetActorRotation().Yaw, 0.0);
	const FVector Base = PlayerPawn->GetActorLocation();
	for (int32 Index = 0; Index < Officers.Num(); ++Index)
	{
		if (!Officers[Index])
		{
			continue;
		}
		if (Index >= Wanted)
		{
			Officers[Index]->StandDown();
			continue;
		}
		// They come up from behind the detective, spread out, and take a place either side.
		const float Side = (Index % 2 == 0 ? 1.0f : -1.0f) * (160.0f + 110.0f * (Index / 2));
		FVector ArriveAt = Base + Facing.RotateVector(FVector(-1100.0, Side, 0.0));
		ArriveAt.Z = Base.Z + 30.0;
		Officers[Index]->SendIn(ArriveAt, Facing.RotateVector(FVector(-120.0, Side, 0.0)), bArrivingSwat);
	}
	bOnScene = true;
	QuietFor = 0.0f;
	PlayerController->ShowMessage(
		FText::FromString(bArrivingSwat ? TEXT("SWAT ON SCENE") : TEXT("BACKUP ON SCENE")),
		FText::FromString(bArrivingSwat
			? TEXT("Four officers in grey are coming up behind you. They will shoot back at anyone shooting and take in anyone who gives up.")
			: TEXT("Two uniformed officers are coming up behind you. They will shoot back at anyone shooting and take in anyone who gives up.")),
		7.0f);
}

void AUOBackupManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || !GameInstance || PlayerController->IsModalOpen())
	{
		return;
	}

	SinceLastRequest += DeltaSeconds;

	// A request made in a conversation.
	const FName BackupFlag(TEXT("backup_request"));
	const FName SwatFlag(TEXT("swat_request"));
	const bool bWantsBackup = GameInstance->GetState().IsGearOn(BackupFlag);
	const bool bWantsSwat = GameInstance->GetState().IsGearOn(SwatFlag);
	if (bWantsBackup || bWantsSwat)
	{
		GameInstance->GetMutableState().SetGear(BackupFlag, false);
		GameInstance->GetMutableState().SetGear(SwatFlag, false);

		const int32 Armed = CountArmedNear(PlayerPawn->GetActorLocation(), 7000.0f);
		if (bOnScene || ArrivingIn >= 0.0f)
		{
			PlayerController->ShowMessage(FText::FromString(TEXT("DISPATCH")), FText::FromString(TEXT("Units are already with you or on their way, Detective.")), 5.0f);
		}
		else if (bWantsSwat && !FUOBackupRules::MayRequestSwat(Armed, SinceLastRequest))
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("DISPATCH: SWAT DENIED")),
				FText::FromString(Armed < 2
					? TEXT("The duty lieutenant will not roll SWAT for that. It takes at least two armed suspects in front of you. Ask for patrol backup.")
					: TEXT("SWAT is still standing down from the last one. Ask for patrol backup.")),
				7.0f);
			GameInstance->ModifyReputation(EUOReputationStat::DepartmentTrust, Armed < 2 ? -1 : 0);
		}
		else if (!bWantsSwat && !FUOBackupRules::MayRequestBackup(SinceLastRequest))
		{
			PlayerController->ShowMessage(FText::FromString(TEXT("DISPATCH")), FText::FromString(TEXT("Every unit is tied up, Detective. Try again in a minute or two.")), 5.0f);
		}
		else
		{
			bArrivingSwat = bWantsSwat;
			ArrivingIn = bWantsSwat ? FUOBackupRules::SwatDelay() : FUOBackupRules::BackupDelay();
			SinceLastRequest = 0.0f;
			PlayerController->ShowMessage(
				FText::FromString(bWantsSwat ? TEXT("DISPATCH: SWAT ROLLING") : TEXT("DISPATCH: BACKUP ROLLING")),
				FText::FromString(FString::Printf(TEXT("About %d seconds out. Hold what you have."), FMath::RoundToInt32(ArrivingIn))),
				6.0f);
		}
	}

	if (ArrivingIn >= 0.0f)
	{
		ArrivingIn -= DeltaSeconds;
		// They do not pile out next to a moving car: they arrive once the detective is on foot.
		if (ArrivingIn < 0.0f && !PlayerController->IsDriving())
		{
			Arrive(PlayerController, PlayerPawn);
		}
		else if (ArrivingIn < 0.0f)
		{
			ArrivingIn = 0.5f;
		}
		return;
	}

	if (!bOnScene)
	{
		return;
	}

	// They stay while there is work, and a little after. Driving away sends them home.
	bool bAnyBusy = false;
	for (const AUOBackupOfficer* Officer : Officers)
	{
		bAnyBusy = bAnyBusy || (Officer && Officer->IsOnScene() && Officer->IsBusy());
	}
	QuietFor = bAnyBusy ? 0.0f : QuietFor + DeltaSeconds;
	if (QuietFor > 25.0f || PlayerController->IsDriving())
	{
		for (AUOBackupOfficer* Officer : Officers)
		{
			if (Officer)
			{
				Officer->StandDown();
			}
		}
		bOnScene = false;
		PlayerController->ShowMessage(FText::FromString(TEXT("UNITS CLEAR")), FText::FromString(TEXT("The officers with you have gone back on patrol.")), 4.0f);
	}
}
