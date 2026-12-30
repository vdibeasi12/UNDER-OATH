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

void AUODispatch::EndCall(bool bCleared, bool bAnnounce)
{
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
			PlayerController->ShowMessage(
				FText::FromString(TEXT("CALL CLEARED")),
				FText::FromString(FString::Printf(TEXT("%s: scene secure. Dispatch has logged it to you."), *CallName.ToLower())),
				7.0f);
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
		NextCallIn -= DeltaSeconds;
		if (NextCallIn <= 0.0f && !TryStartCall(PlayerLocation))
		{
			NextCallIn = 20.0f;
		}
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
