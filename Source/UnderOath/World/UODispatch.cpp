#include "World/UODispatch.h"
#include "Combat/UOEnemyCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"
#include "Vehicles/UOVehicle.h"
#include "World/UOCityDirector.h"
#include "World/UOFleeingCar.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	struct FDispatchCallType
	{
		const TCHAR* Name;
		const TCHAR* Who;
		const TCHAR* Suspect;
		int32 Count;
	};

	const FDispatchCallType DispatchCallTypes[] =
	{
		{ TEXT("MUGGING IN PROGRESS"), TEXT("One armed man"), TEXT("mugger"), 1 },
		{ TEXT("ARMED ROBBERY"), TEXT("Two armed men"), TEXT("armed robber"), 2 },
		{ TEXT("SHOTS FIRED"), TEXT("Three armed men"), TEXT("shooter"), 3 },
		{ TEXT("CARJACKING"), TEXT("Two armed men"), TEXT("carjacker"), 2 }
	};

	const int32 DispatchPoolSize = 3;
}

AUODispatch::AUODispatch()
{
	PrimaryActorTick.bCanEverTick = true;
	Random.Initialize(4242);
}

FString AUODispatch::DirectionWord(const FVector2D& From, const FVector2D& To)
{
	const FVector2D Delta = To - From;
	if (Delta.IsNearlyZero())
	{
		return TEXT("here");
	}

	// Bearing clockwise from north, in eighths of a turn.
	float Bearing = FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Delta.Y), static_cast<float>(Delta.X)));
	if (Bearing < 0.0f)
	{
		Bearing += 360.0f;
	}
	static const TCHAR* Words[] = { TEXT("north"), TEXT("north-east"), TEXT("east"), TEXT("south-east"), TEXT("south"), TEXT("south-west"), TEXT("west"), TEXT("north-west") };
	return Words[FMath::RoundToInt32(Bearing / 45.0f) % 8];
}

void AUODispatch::Setup(const TArray<FUORoadSegment>& InSegments)
{
	Segments = InSegments;
	NextCallIn = FirstCallDelay;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Pool.Reset();
	for (int32 Index = 0; Index < DispatchPoolSize; ++Index)
	{
		AUOEnemyCharacter* Enemy = World->SpawnActor<AUOEnemyCharacter>(AUOEnemyCharacter::StaticClass(), FTransform(FVector(0.0, 300.0 * Index, -4000.0)), Params);
		if (Enemy)
		{
			Enemy->bPooled = true;
			Enemy->BodyColor = FLinearColor(0.45f, 0.3f, 0.05f);
			Pool.Add(Enemy);
		}
	}

	Runner = World->SpawnActor<AUOFleeingCar>(AUOFleeingCar::StaticClass(), FTransform(FVector(0.0, 0.0, -6000.0)), Params);
	if (Runner)
	{
		Runner->Setup(Segments);
	}

	// A red pillar over the call, so it can be told apart from the yellow mission marker.
	Beacon = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform::Identity, Params);
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Beacon && Cube)
	{
		UStaticMeshComponent* Component = Beacon->GetStaticMeshComponent();
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(Cube);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Beacon->SetActorScale3D(FVector(0.3, 0.3, 50.0));
		UOPlaceholderMaterial::Tint(Component, FLinearColor(0.95f, 0.1f, 0.05f));
		Beacon->SetActorHiddenInGame(true);
	}
}

bool AUODispatch::TryStartCall(const FVector2D& PlayerLocation)
{
	if (Segments.Num() == 0 || Pool.Num() == 0)
	{
		return false;
	}

	// About one call in four is a car on the run.
	if (Runner && Random.RandRange(0, 3) == 0 && TryStartPursuit(PlayerLocation))
	{
		return true;
	}

	for (int32 Attempt = 0; Attempt < 40; ++Attempt)
	{
		const FUORoadSegment& Segment = Segments[Random.RandRange(0, Segments.Num() - 1)];
		const FVector2D Along = FMath::Lerp(Segment.A, Segment.B, Random.FRandRange(0.15f, 0.85f));
		const FVector2D Direction = (Segment.B - Segment.A).GetSafeNormal();
		const FVector2D Side(-Direction.Y, Direction.X);
		const FVector2D Spot = Along + Side * (Segment.Width * 0.5f + 320.0f);

		const float Range = static_cast<float>(FVector2D::Distance(Spot, PlayerLocation));
		if (Range < 6000.0f || Range > 16000.0f)
		{
			continue;
		}

		const FDispatchCallType& Type = DispatchCallTypes[Random.RandRange(0, static_cast<int32>(UE_ARRAY_COUNT(DispatchCallTypes)) - 1)];
		Deployed = FMath::Min(Type.Count, Pool.Num());
		for (int32 Index = 0; Index < Deployed; ++Index)
		{
			if (Pool[Index])
			{
				const FVector2D Offset = Direction * (Index * 220.0f - 220.0f);
				Pool[Index]->Deploy(FVector(Spot.X + Offset.X, Spot.Y + Offset.Y, 100.0), TEXT("dispatch"), FText::FromString(Type.Suspect));
			}
		}

		CallLocation = Spot;
		CallName = Type.Name;
		TimeLeft = CallDuration;
		bActive = true;

		if (Beacon)
		{
			Beacon->SetActorLocation(FVector(Spot.X, Spot.Y, 2850.0));
			Beacon->SetActorHiddenInGame(false);
		}

		if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerController->ShowMessage(
				FText::FromString(FString::Printf(TEXT("DISPATCH: %s"), Type.Name)),
				FText::FromString(FString::Printf(TEXT("%s, about %d m to the %s. Look for the red marker. Respond if you can; another unit will take it if you can't."),
					Type.Who, FMath::RoundToInt32(Range / 100.0f), *DirectionWord(PlayerLocation, Spot))),
				10.0f);
		}
		UE_LOG(LogUnderOath, Log, TEXT("Dispatch call started: %s"), Type.Name);
		return true;
	}
	return false;
}

bool AUODispatch::TryStartPursuit(const FVector2D& PlayerLocation)
{
	for (int32 Attempt = 0; Attempt < 40; ++Attempt)
	{
		const int32 SegmentIndex = Random.RandRange(0, Segments.Num() - 1);
		const FUORoadSegment& Segment = Segments[SegmentIndex];
		if (!Segment.bTraffic)
		{
			continue;
		}

		const FVector2D Spot = (Segment.A + Segment.B) * 0.5;
		const float Range = static_cast<float>(FVector2D::Distance(Spot, PlayerLocation));
		if (Range < 4000.0f || Range > 11000.0f)
		{
			continue;
		}

		Runner->BeginRun(SegmentIndex, PlayerLocation);
		CallLocation = Spot;
		CallName = TEXT("STOLEN VEHICLE");
		TimeLeft = CallDuration + 60.0f;
		LostFor = 0.0f;
		Deployed = 0;
		bActive = true;
		bPursuit = true;
		bPursuitNudged = false;

		if (Beacon)
		{
			Beacon->SetActorLocation(FVector(Spot.X, Spot.Y, 2850.0));
			Beacon->SetActorHiddenInGame(false);
		}

		if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("DISPATCH: STOLEN VEHICLE")),
				FText::FromString(FString::Printf(TEXT("A red car, about %d m to the %s, and it is moving. The red marker follows it. Get in a car, catch up and stay on its tail until the driver gives up. Blocking its way works faster."),
					FMath::RoundToInt32(Range / 100.0f), *DirectionWord(PlayerLocation, Spot))),
				12.0f);
		}
		UE_LOG(LogUnderOath, Log, TEXT("Dispatch call started: STOLEN VEHICLE"));
		return true;
	}
	return false;
}

void AUODispatch::TickPursuit(float DeltaSeconds, const FVector2D& PlayerLocation)
{
	if (!Runner)
	{
		EndCall(false, false);
		return;
	}

	const FVector RunnerLocation = Runner->GetActorLocation();
	if (Beacon)
	{
		Beacon->SetActorLocation(FVector(RunnerLocation.X, RunnerLocation.Y, 2850.0));
	}

	if (Runner->GetRunState() == EUOFleeingCarState::Stopped)
	{
		EndCall(true, true);
		return;
	}

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!bPursuitNudged && Runner->GetPressure() >= 0.5f && PlayerController)
	{
		bPursuitNudged = true;
		PlayerController->ShowMessage(FText::FromString(TEXT("PURSUIT")), FText::FromString(TEXT("The driver is losing their nerve. Stay on them.")), 4.0f);
	}

	// Out of sight for a while, or the clock has run out with the car nowhere near: it got away.
	const float Range = static_cast<float>(FVector2D::Distance(FVector2D(RunnerLocation.X, RunnerLocation.Y), PlayerLocation));
	LostFor = Range > 20000.0f ? LostFor + DeltaSeconds : 0.0f;
	TimeLeft -= DeltaSeconds;
	if (LostFor > 15.0f || (TimeLeft <= 0.0f && Range > 3500.0f))
	{
		EndCall(false, true);
	}
}

void AUODispatch::EndCall(bool bCleared, bool bAnnounce)
{
	const bool bWasPursuit = bPursuit;
	bPursuit = false;
	if (Runner)
	{
		Runner->Park();
	}

	for (AUOEnemyCharacter* Enemy : Pool)
	{
		if (Enemy)
		{
			Enemy->Retire();
		}
	}
	if (Beacon)
	{
		Beacon->SetActorHiddenInGame(true);
	}

	bActive = false;
	Deployed = 0;
	NextCallIn = Random.FRandRange(MinGap, MaxGap);
	if (UUOCityDirector* Director = GetWorld() ? GetWorld()->GetSubsystem<UUOCityDirector>() : nullptr)
	{
		Director->Release(UUOCityDirector::DispatchKind());
	}

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();

	if (bCleared && GameInstance)
	{
		++GameInstance->GetMutableState().DispatchCallsAnswered;
		GameInstance->ModifyReputation(EUOReputationStat::PublicReputation, 2);
		GameInstance->ModifyReputation(EUOReputationStat::DepartmentTrust, 1);
	}

	if (bAnnounce && PlayerController)
	{
		if (bCleared)
		{
			if (bWasPursuit)
			{
				PlayerController->ShowMessage(
					FText::FromString(TEXT("CALL CLEARED")),
					FText::FromString(TEXT("The driver has pulled over with their hands on the wheel. A patrol unit is taking them in, and dispatch has logged the stop to you.")),
					8.0f);
			}
			else
			{
				PlayerController->ShowMessage(
					FText::FromString(TEXT("CALL CLEARED")),
					FText::FromString(FString::Printf(TEXT("%s: scene secure. Dispatch has logged it to you."), *CallName.ToLower())),
					7.0f);
			}
		}
		else if (bWasPursuit)
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("DISPATCH")),
				FText::FromString(TEXT("The stolen car has got away. All units, stand down.")),
				6.0f);
		}
		else
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("DISPATCH")),
				FText::FromString(TEXT("Another unit has taken that call.")),
				5.0f);
		}
	}
}

void AUODispatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || PlayerController->IsModalOpen())
	{
		return;
	}

	const FVector PlayerLocation3D = PlayerPawn->GetActorLocation();
	const FVector2D PlayerLocation(PlayerLocation3D.X, PlayerLocation3D.Y);

	if (!bActive)
	{
		// No radio traffic while the detective is somewhere under a cover identity.
		FText CoverZone;
		float Suspicion = 0.0f;
		if (PlayerController->GetCover(CoverZone, Suspicion))
		{
			return;
		}

		// A call only reaches the detective over a radio: the one they carry, if it is on, or the one in the police car.
		UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
		const AUOVehicle* Vehicle = Cast<AUOVehicle>(PlayerPawn);
		const bool bCarRadio = Vehicle && Vehicle->IsPoliceCar();
		if (!GameInstance || !(bCarRadio || GameInstance->GetState().IsGearOn(FName(TEXT("radio")))))
		{
			return;
		}

		// Asked dispatch for work on the phone: the next call comes straight away.
		if (GameInstance->GetState().IsGearOn(FName(TEXT("dispatch_request"))))
		{
			GameInstance->GetMutableState().SetGear(FName(TEXT("dispatch_request")), false);
			NextCallIn = FMath::Min(NextCallIn, 6.0f);
			bRequestedCall = true;
		}

		NextCallIn -= DeltaSeconds;
		if (NextCallIn <= 0.0f)
		{
			// One thing at a time: ask the city director before starting anything.
			UUOCityDirector* Director = GetWorld() ? GetWorld()->GetSubsystem<UUOCityDirector>() : nullptr;
			if (Director && !Director->MayStart(UUOCityDirector::DispatchKind(), bRequestedCall))
			{
				NextCallIn = 5.0f;
			}
			else if (!TryStartCall(PlayerLocation))
			{
				NextCallIn = 20.0f;
			}
			else
			{
				bRequestedCall = false;
				if (Director)
				{
					Director->Claim(UUOCityDirector::DispatchKind());
				}
			}
		}
		return;
	}

	if (bPursuit)
	{
		TickPursuit(DeltaSeconds, PlayerLocation);
		return;
	}

	// Has everyone been shot or arrested? Or was the scene wiped by a reload or the detective going down?
	bool bAllDefeated = true;
	bool bAnyFighting = false;
	bool bWiped = false;
	for (int32 Index = 0; Index < Deployed && Index < Pool.Num(); ++Index)
	{
		const AUOEnemyCharacter* Enemy = Pool[Index];
		if (!Enemy)
		{
			continue;
		}
		if (!Enemy->WasDefeated())
		{
			bAllDefeated = false;
			bWiped = bWiped || Enemy->GetEnemyState() == EUOEnemyState::Gone;
		}
		bAnyFighting = bAnyFighting || Enemy->GetEnemyState() == EUOEnemyState::Fighting;
	}

	if (bAllDefeated)
	{
		EndCall(true, true);
		return;
	}
	if (bWiped)
	{
		EndCall(false, false);
		return;
	}

	TimeLeft -= DeltaSeconds;
	if (TimeLeft <= 0.0f && !bAnyFighting)
	{
		EndCall(false, true);
	}
}
