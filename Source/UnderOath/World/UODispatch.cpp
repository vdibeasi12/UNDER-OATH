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
#include "World/UOHelicopter.h"
#include "World/UOPlaceholderMaterial.h"
#include "World/UOStores.h"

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

	Helicopter = World->SpawnActor<AUOHelicopter>(AUOHelicopter::StaticClass(), FTransform(FVector(0.0, 6000.0, -7000.0)), Params);

	// A spike strip: a dark bar across the road, hidden until a unit lays one.
	Strip = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform::Identity, Params);
	if (UStaticMesh* StripMesh = Strip ? LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")) : nullptr)
	{
		UStaticMeshComponent* StripComponent = Strip->GetStaticMeshComponent();
		StripComponent->SetMobility(EComponentMobility::Movable);
		StripComponent->SetStaticMesh(StripMesh);
		StripComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		StripComponent->SetCastShadow(false);
		UOPlaceholderMaterial::Tint(StripComponent, FLinearColor(0.9f, 0.75f, 0.05f));
		Strip->SetActorHiddenInGame(true);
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

	// And about one in four of the rest is a store being held up.
	if (Random.RandRange(0, 3) == 0 && TryStartStoreRobbery(PlayerLocation))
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

bool AUODispatch::TryStartStoreRobbery(const FVector2D& PlayerLocation)
{
	const TArray<FUOStore>& Stores = UOStores::All();
	for (int32 Attempt = 0; Attempt < 12 && Stores.Num() > 0; ++Attempt)
	{
		const FUOStore& Store = Stores[Random.RandRange(0, Stores.Num() - 1)];
		const FVector2D Middle = Store.Middle();
		const float Range = static_cast<float>(FVector2D::Distance(Middle, PlayerLocation));
		// Not while the detective is standing in it, and not the far side of the map.
		if (Range < 2500.0f || Range > 60000.0f)
		{
			continue;
		}

		// Two of them: one at the counter, one watching the door from inside.
		const FVector2D Counter = Store.CounterSpot();
		const FVector2D AtCounter = Counter + (Middle - Counter).GetSafeNormal() * 170.0;
		const FVector2D ByDoor = Middle + (Store.Doorstep() - Middle).GetSafeNormal() * 150.0 + FVector2D(90.0, 90.0);
		Deployed = FMath::Min(2, Pool.Num());
		for (int32 Index = 0; Index < Deployed; ++Index)
		{
			if (Pool[Index])
			{
				const FVector2D Spot = Index == 0 ? AtCounter : ByDoor;
				Pool[Index]->Deploy(FVector(Spot.X, Spot.Y, 100.0), TEXT("dispatch"), FText::FromString(TEXT("robber")));
			}
		}

		CallLocation = Middle;
		CallName = TEXT("STORE ROBBERY");
		StoreId = FName(Store.Id);
		TimeLeft = CallDuration + 30.0f;
		bActive = true;

		if (Beacon)
		{
			Beacon->SetActorLocation(FVector(Middle.X, Middle.Y, 2850.0));
			Beacon->SetActorHiddenInGame(false);
		}

		if (AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0)))
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("DISPATCH: STORE ROBBERY IN PROGRESS")),
				FText::FromString(FString::Printf(TEXT("%s, about %d m to the %s. Two armed men inside and staff behind the counter. Look for the red marker. Go in through the door; there is only the one."),
					Store.Name, FMath::RoundToInt32(Range / 100.0f), *DirectionWord(PlayerLocation, Middle))),
				12.0f);
		}
		UE_LOG(LogUnderOath, Log, TEXT("Dispatch call started: STORE ROBBERY at %s"), Store.Name);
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

void AUODispatch::HideStrip()
{
	StripReadyIn = -1.0f;
	bStripDown = false;
	if (Strip)
	{
		Strip->SetActorHiddenInGame(true);
	}
}

void AUODispatch::UpdateSupport(float DeltaSeconds, const FVector2D& PlayerLocation)
{
	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	AUOPlayerController* Radio = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	if (!GameInstance || !Radio)
	{
		return;
	}
	SinceAirRequest += DeltaSeconds;

	const FName SpikeFlag(TEXT("spike_request"));
	const FName AirFlag(TEXT("air_request"));
	const bool bWantsSpikes = GameInstance->GetState().IsGearOn(SpikeFlag);
	const bool bWantsAir = GameInstance->GetState().IsGearOn(AirFlag);
	if (bWantsSpikes || bWantsAir)
	{
		GameInstance->GetMutableState().SetGear(SpikeFlag, false);
		GameInstance->GetMutableState().SetGear(AirFlag, false);
	}

	// ---- Spike strips
	if (bWantsSpikes)
	{
		FVector2D Ahead;
		FVector2D RoadDirection;
		if (!bActive || !bPursuit || !Runner)
		{
			Radio->ShowMessage(FText::FromString(TEXT("DISPATCH")), FText::FromString(TEXT("There is nobody running to lay a strip for, Detective.")), 5.0f);
		}
		else if (bStripUsed)
		{
			Radio->ShowMessage(FText::FromString(TEXT("DISPATCH")), FText::FromString(TEXT("That was the only strip unit in the sector. You have had it.")), 5.0f);
		}
		else if (Runner->GetPointAhead(4200.0f, Ahead, RoadDirection))
		{
			bStripUsed = true;
			StripLocation = Ahead;
			StripReadyIn = 5.0f;
			bStripDown = false;
			if (Strip)
			{
				// Across the road, not along it.
				Strip->SetActorLocationAndRotation(FVector(Ahead.X, Ahead.Y, 6.0), FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(RoadDirection.Y, RoadDirection.X)), 0.0));
				Strip->SetActorScale3D(FVector(0.5, 7.0, 0.08));
				Strip->SetActorHiddenInGame(true);
			}
			Radio->ShowMessage(
				FText::FromString(TEXT("DISPATCH: SPIKE STRIP")),
				FText::FromString(TEXT("A unit is laying a strip on the road ahead of the car. Five seconds. If the driver turns off first, or is through before it is down, it is wasted.")),
				7.0f);
		}
	}
	if (StripReadyIn >= 0.0f && bPursuit && Runner)
	{
		const FVector RunnerLocation = Runner->GetActorLocation();
		const float ToStrip = static_cast<float>(FVector2D::Distance(FVector2D(RunnerLocation.X, RunnerLocation.Y), StripLocation));
		if (!bStripDown)
		{
			StripReadyIn -= DeltaSeconds;
			if (StripReadyIn <= 0.0f)
			{
				StripReadyIn = 0.0f;
				bStripDown = true;
				if (Strip)
				{
					Strip->SetActorHiddenInGame(false);
				}
			}
		}
		else if (ToStrip <= 300.0f && !Runner->HasBlownTires())
		{
			Runner->BlowTires();
			Radio->ShowMessage(
				FText::FromString(TEXT("TYRES GONE")),
				FText::FromString(TEXT("The car went over the strip. It is running on its rims at less than half speed and the driver knows it is over. Stay on it.")),
				7.0f);
		}
	}

	// ---- Air support
	if (bWantsAir)
	{
		if (Helicopter && Helicopter->IsUp())
		{
			Radio->ShowMessage(FText::FromString(TEXT("AIR ONE")), FText::FromString(TEXT("\"Already overhead, Detective. Look up.\"")), 4.0f);
		}
		else if (!Helicopter || !FUOAirSupport::MayRequest(bActive, SinceAirRequest))
		{
			Radio->ShowMessage(
				FText::FromString(TEXT("DISPATCH: AIR SUPPORT DENIED")),
				FText::FromString(bActive
					? TEXT("Air One is refuelling. It will be a few minutes.")
					: TEXT("Air One does not fly for nothing. It needs a live call or a chase.")),
				6.0f);
		}
		else
		{
			SinceAirRequest = 0.0f;
			AirTimeLeft = FUOAirSupport::StaySeconds();
			AirReportIn = 9.0f;
			Helicopter->FlyIn(CallLocation, PlayerLocation);
			Radio->ShowMessage(
				FText::FromString(TEXT("AIR ONE")),
				FText::FromString(bPursuit
					? TEXT("\"Air One inbound. Once I have eyes on the car it is not getting lost, and I will call its turns for you.\"")
					: TEXT("\"Air One inbound. I will put the light on it and tell you what I see.\"")),
				7.0f);
		}
	}

	if (Helicopter && Helicopter->IsUp())
	{
		if (!bActive)
		{
			Helicopter->FlyOff();
			return;
		}
		const FVector2D Watching = bPursuit && Runner ? FVector2D(Runner->GetActorLocation().X, Runner->GetActorLocation().Y) : CallLocation;
		Helicopter->SetWatch(Watching);

		AirTimeLeft -= DeltaSeconds;
		if (AirTimeLeft <= 0.0f)
		{
			Helicopter->FlyOff();
			Radio->ShowMessage(FText::FromString(TEXT("AIR ONE")), FText::FromString(TEXT("\"Air One is bingo fuel and returning to base. Good luck down there.\"")), 5.0f);
			return;
		}

		AirReportIn -= DeltaSeconds;
		if (AirReportIn <= 0.0f && Helicopter->IsOverhead())
		{
			AirReportIn = 16.0f;
			const int32 Metres = FMath::RoundToInt32(static_cast<float>(FVector2D::Distance(Watching, PlayerLocation)) / 100.0f);
			if (bPursuit)
			{
				Radio->ShowMessage(FText::FromString(TEXT("AIR ONE")),
					FText::FromString(FString::Printf(TEXT("\"Eyes on the red car. It is %d m to your %s.\""), Metres, *DirectionWord(PlayerLocation, Watching))), 5.0f);
			}
			else
			{
				int32 Armed = 0;
				for (int32 Index = 0; Index < Deployed && Index < Pool.Num(); ++Index)
				{
					if (Pool[Index] && (Pool[Index]->GetEnemyState() == EUOEnemyState::Guarding || Pool[Index]->GetEnemyState() == EUOEnemyState::Fighting))
					{
						++Armed;
					}
				}
				Radio->ShowMessage(FText::FromString(TEXT("AIR ONE")),
					FText::FromString(FString::Printf(TEXT("\"I count %d still armed at the scene, %d m to your %s.\""), Armed, Metres, *DirectionWord(PlayerLocation, Watching))), 5.0f);
			}
		}
	}
}

bool AUODispatch::StartPursuitFrom(int32 SegmentIndex, const FVector2D& Threat)
{
	UUOCityDirector* Director = GetWorld() ? GetWorld()->GetSubsystem<UUOCityDirector>() : nullptr;
	if (bActive || !Runner || !Segments.IsValidIndex(SegmentIndex) || (Director && !Director->MayStart(UUOCityDirector::DispatchKind(), true)))
	{
		return false;
	}

	Runner->BeginRun(SegmentIndex, Threat);
	CallLocation = (Segments[SegmentIndex].A + Segments[SegmentIndex].B) * 0.5;
	CallName = TEXT("STOLEN VEHICLE");
	TimeLeft = CallDuration + 60.0f;
	LostFor = 0.0f;
	Deployed = 0;
	bActive = true;
	bPursuit = true;
	bPursuitNudged = false;
	if (Beacon)
	{
		Beacon->SetActorLocation(FVector(CallLocation.X, CallLocation.Y, 2850.0));
		Beacon->SetActorHiddenInGame(false);
	}
	if (Director)
	{
		Director->Claim(UUOCityDirector::DispatchKind());
	}
	UE_LOG(LogUnderOath, Log, TEXT("Pursuit started from a plate check."));
	return true;
}

FString AUODispatch::DescribeCall(const FVector2D& From) const
{
	if (!bActive)
	{
		return TEXT("No active call. Dispatch will radio the next one.");
	}
	const FVector2D Where = bPursuit && Runner ? FVector2D(Runner->GetActorLocation().X, Runner->GetActorLocation().Y) : CallLocation;
	return FString::Printf(TEXT("%s. About %d m to the %s. %d seconds before another unit takes it."),
		*CallName, FMath::RoundToInt32(static_cast<float>(FVector2D::Distance(Where, From)) / 100.0f), *DirectionWord(From, Where), FMath::Max(FMath::RoundToInt32(TimeLeft), 0));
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
	// With the helicopter on it, a car cannot be lost and the clock does not run.
	const bool bWatchedFromAir = Helicopter && Helicopter->IsOverhead();
	LostFor = Range > 20000.0f && !bWatchedFromAir ? LostFor + DeltaSeconds : 0.0f;
	TimeLeft -= bWatchedFromAir ? 0.0f : DeltaSeconds;
	if (LostFor > 15.0f || (TimeLeft <= 0.0f && Range > 3500.0f))
	{
		EndCall(false, true);
	}
}

void AUODispatch::EndCall(bool bCleared, bool bAnnounce)
{
	const bool bWasPursuit = bPursuit;
	bPursuit = false;
	HideStrip();
	bStripUsed = false;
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

	const FName EndedStore = StoreId;
	StoreId = NAME_None;
	if (bCleared && GameInstance && !EndedStore.IsNone())
	{
		// Whoever is behind the counter will have something to say about it.
		GameInstance->GetMutableState().SetGear(FName(*FString::Printf(TEXT("store_%s_saved"), *EndedStore.ToString())), true);
		GameInstance->RecordDiscovery(TEXT("store_robbery_stopped"));
	}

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
					FText::FromString(EndedStore.IsNone()
						? FString::Printf(TEXT("%s: scene secure. Dispatch has logged it to you."), *CallName.ToLower())
						: FString(TEXT("Store robbery: scene secure. Whoever is behind the counter will want a word before you go."))),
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

	UpdateSupport(DeltaSeconds, PlayerLocation);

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
