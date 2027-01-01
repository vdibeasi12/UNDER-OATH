#include "World/UOStreetCrime.h"
#include "Combat/UOEnemyCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Figures/UOHumanFigureComponent.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Organizations/UOOrganizationLibrary.h"
#include "Player/UOPlayerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UnderOath.h"
#include "World/UOCityDirector.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	const FUOStreetCrimeType StreetCrimeTypes[] =
	{
		{ TEXT("MUGGING"),
		  TEXT("A man has somebody backed against the wall with a gun in their ribs. He has seen you."),
		  TEXT("mugger"),
		  TEXT("The victim gets their wallet back and cannot stop shaking your hand."),
		  1, true, true, false, 2, TEXT("") },
		{ TEXT("BREAK-IN"),
		  TEXT("Somebody is working a crowbar into a door that is not theirs. Walk up on them before they get inside."),
		  TEXT("burglar"),
		  TEXT("The door is still on its hinges, and the owner will never know how close it was."),
		  1, false, false, false, 2, TEXT("suburbs downtown country core chinatown") },
		{ TEXT("DRUG DEAL"),
		  TEXT("Two people, a handshake that lasts too long, and one of them keeps checking the street. Walk up on the one doing the selling."),
		  TEXT("dealer"),
		  TEXT("The buyer is gone before you turn round. What the dealer was carrying goes into evidence."),
		  1, false, true, false, 1, TEXT("downtown industrial core") },
		{ TEXT("GANG SHAKEDOWN"),
		  TEXT("Three of them, all in the same colours, are leaning on a shopkeeper for this week's money. They are armed, and they have seen you."),
		  TEXT("gang member"),
		  TEXT("The shopkeeper keeps this week's money. Word about who stopped it will go round the block."),
		  3, true, true, false, 4, TEXT(""), true },
		{ TEXT("ARMED ROBBERY"),
		  TEXT("Two men with guns out are emptying somebody's bags onto the pavement. They have seen you."),
		  TEXT("armed robber"),
		  TEXT("Everything goes back in the bags. The owner counts it twice."),
		  2, true, true, false, 3, TEXT("downtown core suburbs chinatown") },
		{ TEXT("YOU ARE BEING ROBBED"),
		  TEXT("\"Wallet. Phone. Slow.\" He does not know what you do for a living. He is right behind you, and he is armed."),
		  TEXT("mugger"),
		  TEXT("He picked the wrong person. You keep your wallet."),
		  1, true, false, true, 1, TEXT("") }
	};

	const int32 StreetCrimePoolSize = 3;
	const FLinearColor StreetCrimeDefaultColor(0.3f, 0.05f, 0.35f);
	const FVector StreetCrimeHidingPlace(600.0, 0.0, -5000.0);
}

int32 AUOStreetCrime::NumTypes()
{
	return static_cast<int32>(UE_ARRAY_COUNT(StreetCrimeTypes));
}

const FUOStreetCrimeType& AUOStreetCrime::GetType(int32 Index)
{
	return StreetCrimeTypes[FMath::Clamp(Index, 0, NumTypes() - 1)];
}

AUOStreetCrime::AUOStreetCrime()
{
	PrimaryActorTick.bCanEverTick = true;
	Random.Initialize(90210);
}

void AUOStreetCrime::Setup(const TArray<FUORoadSegment>& InSegments)
{
	Segments = InSegments;
	NextIn = FirstDelay;

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	Pool.Reset();
	for (int32 Index = 0; Index < StreetCrimePoolSize; ++Index)
	{
		AUOEnemyCharacter* Enemy = World->SpawnActor<AUOEnemyCharacter>(AUOEnemyCharacter::StaticClass(), FTransform(FVector(1200.0, 300.0 * Index, -4000.0)), Params);
		if (Enemy)
		{
			Enemy->bPooled = true;
			// Street criminals mind their own business until a detective walks up. Nobody opens fire from across the road.
			Enemy->SightRange = 1300.0f;
			Enemy->BodyColor = StreetCrimeDefaultColor;
			Pool.Add(Enemy);
		}
	}

	const auto MakeShape = [World, &Params](const TCHAR* MeshPath, const FVector& Scale, const FLinearColor& Color) -> AStaticMeshActor*
	{
		AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(StreetCrimeHidingPlace), Params);
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, MeshPath);
		if (Actor && Mesh)
		{
			UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetStaticMesh(Mesh);
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Component->SetCastShadow(false);
			Actor->SetActorScale3D(Scale);
			UOPlaceholderMaterial::Tint(Component, Color);
			Actor->SetActorHiddenInGame(true);
		}
		return Actor;
	};

	// The person being robbed, or the buyer: a pale figure who takes no part.
	Bystander = MakeShape(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"), FVector(1.0, 1.0, 1.0), FLinearColor(0.75f, 0.7f, 0.55f));
	if (Bystander)
	{
		// The cylinder only anchors the actor. What is drawn is a person.
		Bystander->GetStaticMeshComponent()->SetVisibility(false);
		UUOHumanFigureComponent* BystanderFigure = NewObject<UUOHumanFigureComponent>(Bystander);
		BystanderFigure->SetupAttachment(Bystander->GetRootComponent());
		BystanderFigure->RegisterComponent();
		BystanderFigure->SetJacketColor(FLinearColor(0.75f, 0.7f, 0.55f));
		BystanderFigure->SetPose(EUOFigurePose::HandsUp);
	}
	// An orange pillar, shorter than the red one dispatch uses.
	Marker = MakeShape(TEXT("/Engine/BasicShapes/Cube.Cube"), FVector(0.25, 0.25, 16.0), FLinearColor(1.0f, 0.45f, 0.05f));
}

bool AUOStreetCrime::TryStart(const FVector2D& PlayerLocation, bool bPlayerOnFoot)
{
	if (Segments.Num() == 0 || Pool.Num() == 0)
	{
		return false;
	}

	const int32 Chosen = Random.RandRange(0, NumTypes() - 1);
	const FUOStreetCrimeType& Type = GetType(Chosen);
	if (Type.bAgainstPlayer && !bPlayerOnFoot)
	{
		// Nobody mugs a moving car. Try again shortly with something else.
		return false;
	}

	for (int32 Attempt = 0; Attempt < 60; ++Attempt)
	{
		const FUORoadSegment& Segment = Segments[Random.RandRange(0, Segments.Num() - 1)];
		const FVector2D Along = FMath::Lerp(Segment.A, Segment.B, Random.FRandRange(0.15f, 0.85f));
		const FVector2D Direction = (Segment.B - Segment.A).GetSafeNormal();
		const FVector2D Side(-Direction.Y, Direction.X);
		const FVector2D Place = Along + Side * (Segment.Width * 0.5f + 300.0f) * (Random.RandRange(0, 1) == 0 ? 1.0f : -1.0f);

		// A gang crime is the work of whoever runs these streets.
		const FName District = FUOCityBuilder::DistrictAt(Place);
		const UUOGameInstance* CrimeInstance = GetGameInstance<UUOGameInstance>();
		const UUOOrganizationLibrary* Organizations = CrimeInstance ? CrimeInstance->GetSubsystem<UUOOrganizationLibrary>() : nullptr;
		const FUOOrganizationDef* Gang = Type.bGang && Organizations ? Organizations->FindGangIn(District) : nullptr;
		if (Type.bGang && !Gang)
		{
			continue;
		}

		// A gang that has been leaned on hard enough loses its streets to a rival, or loses them altogether.
		FString HomeGangName;
		if (Gang && CrimeInstance)
		{
			const FUOPersistentState& CrimeState = CrimeInstance->GetState();
			const EUOGangStatus HomeStatus = FUOFactionRules::StatusFor(CrimeState.GetOrgPressure(Gang->Id));

			const FUOOrganizationDef* Rival = nullptr;
			for (const FName RivalId : Gang->Rivals)
			{
				const FUOOrganizationDef* Candidate = Organizations->FindOrganization(RivalId);
				if (Candidate && Candidate->IsGang() && static_cast<int32>(FUOFactionRules::StatusFor(CrimeState.GetOrgPressure(Candidate->Id))) < static_cast<int32>(EUOGangStatus::Leaderless))
				{
					Rival = Candidate;
					break;
				}
			}

			if (FUOFactionRules::RivalActs(HomeStatus, Rival != nullptr, Random.RandRange(0, 1)))
			{
				HomeGangName = Gang->Name.ToString();
				Gang = Rival;
			}
			else if (HomeStatus == EUOGangStatus::Broken)
			{
				// Nobody is left to work these streets.
				continue;
			}
		}

		const FString AllowedDistricts(Type.Districts);
		if (!AllowedDistricts.IsEmpty() && !AllowedDistricts.Contains(FUOCityBuilder::DistrictAt(Place).ToString()))
		{
			continue;
		}

		const float Range = static_cast<float>(FVector2D::Distance(Place, PlayerLocation));
		const float MinRange = Type.bAgainstPlayer ? 450.0f : 3000.0f;
		const float MaxRange = Type.bAgainstPlayer ? 1000.0f : 6500.0f;
		if (Range < MinRange || Range > MaxRange)
		{
			continue;
		}

		Deployed = FMath::Min(Type.Offenders, Pool.Num());
		for (int32 Index = 0; Index < Deployed; ++Index)
		{
			if (AUOEnemyCharacter* Enemy = Pool[Index])
			{
				const FVector2D Offset = Direction * (Index * 200.0f);
				Enemy->bFights = Type.bViolent;
				Enemy->GiveUpRange = 650.0f;
				Enemy->BodyColor = Gang ? Gang->Color : StreetCrimeDefaultColor;
				Enemy->Deploy(FVector(Place.X + Offset.X, Place.Y + Offset.Y, 100.0), TEXT("street"),
					Gang && !Gang->MemberName.IsEmpty() ? Gang->MemberName : FText::FromString(Type.Offender));
			}
		}

		if (Bystander)
		{
			const FVector2D Beside = Place - Direction * 130.0f;
			Bystander->SetActorLocation(Type.bVictim ? FVector(Beside.X, Beside.Y, 0.0) : StreetCrimeHidingPlace);
			Bystander->SetActorHiddenInGame(!Type.bVictim);
		}

		GangId = Gang ? Gang->Id : NAME_None;
		GangName = Gang ? Gang->Name.ToString() : FString();
		TurfOf = HomeGangName;
		Spot = Place;
		TypeIndex = Chosen;
		TimeLeft = Duration;
		bActive = true;
		bNoticed = false;
		UE_LOG(LogUnderOath, Log, TEXT("Street crime started: %s"), Type.Title);
		return true;
	}
	return false;
}

void AUOStreetCrime::End(bool bStopped, bool bAnnounce)
{
	for (AUOEnemyCharacter* Enemy : Pool)
	{
		if (Enemy)
		{
			Enemy->Retire();
			Enemy->bFights = true;
		}
	}
	if (Bystander)
	{
		Bystander->SetActorHiddenInGame(true);
		Bystander->SetActorLocation(StreetCrimeHidingPlace);
	}
	if (Marker)
	{
		Marker->SetActorHiddenInGame(true);
	}

	if (UUOCityDirector* EndDirector = GetWorld() ? GetWorld()->GetSubsystem<UUOCityDirector>() : nullptr)
	{
		EndDirector->Release(UUOCityDirector::StreetKind());
	}

	const FUOStreetCrimeType& Type = GetType(TypeIndex);
	bActive = false;
	Deployed = 0;
	NextIn = Random.FRandRange(MinGap, MaxGap);

	UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));

	int32 PressureNow = 0;
	if (bStopped && GameInstance)
	{
		GameInstance->ModifyReputation(EUOReputationStat::PublicReputation, Type.Reward);
		GameInstance->ModifyReputation(EUOReputationStat::WitnessConfidence, 1);
		if (!GangId.IsNone())
		{
			// Every one of these that is stopped leans on the gang behind it.
			PressureNow = GameInstance->GetMutableState().ModifyOrgPressure(GangId, 15);
		}
	}
	else if (!bStopped && bAnnounce && GameInstance)
	{
		// Seen, and left alone.
		GameInstance->ModifyReputation(EUOReputationStat::PublicReputation, -1);
	}

	if (bAnnounce && PlayerController)
	{
		if (bStopped && !GangId.IsNone())
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("STOPPED")),
				FText::FromString(FString::Printf(TEXT("%s Police pressure on %s: %d of 100."), Type.Stopped, *GangName, PressureNow)),
				8.0f);
		}
		else if (bStopped)
		{
			PlayerController->ShowMessage(FText::FromString(TEXT("STOPPED")), FText::FromString(Type.Stopped), 7.0f);
		}
		else
		{
			PlayerController->ShowMessage(
				FText::FromString(TEXT("THEY GOT AWAY")),
				FText::FromString(TEXT("Whoever that was has finished and gone. People on the street saw a detective walk past it.")),
				6.0f);
		}
	}
	GangId = NAME_None;
	GangName.Reset();
	TurfOf.Reset();
}

void AUOStreetCrime::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AUOPlayerController* PlayerController = Cast<AUOPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn || PlayerController->IsModalOpen())
	{
		return;
	}

	const FVector PlayerLocation3D = PlayerPawn->GetActorLocation();
	const FVector2D PlayerLocation(PlayerLocation3D.X, PlayerLocation3D.Y);

	UUOCityDirector* Director = GetWorld() ? GetWorld()->GetSubsystem<UUOCityDirector>() : nullptr;

	if (!bActive)
	{
		// Nothing extra while the detective is working under a cover identity.
		FText CoverZone;
		float Suspicion = 0.0f;
		if (PlayerController->GetCover(CoverZone, Suspicion))
		{
			return;
		}

		NextIn -= DeltaSeconds;
		if (NextIn <= 0.0f)
		{
			// Nothing new starts while the detective is busy with something else, or straight after it.
			if (Director && !Director->MayStart(UUOCityDirector::StreetKind(), false))
			{
				NextIn = 5.0f;
			}
			else if (!TryStart(PlayerLocation, Cast<AUOPlayerCharacter>(PlayerPawn) != nullptr))
			{
				NextIn = 10.0f;
			}
		}
		return;
	}

	// A crime nobody has seen yet gives way when a radio call comes in.
	if (!bNoticed && Director && Director->IsHeldByOther(UUOCityDirector::StreetKind()))
	{
		End(false, false);
		return;
	}

	const FUOStreetCrimeType& Type = GetType(TypeIndex);

	if (!bNoticed && FVector2D::Distance(Spot, PlayerLocation) <= NoticeRange)
	{
		bNoticed = true;
		if (Director)
		{
			Director->Claim(UUOCityDirector::StreetKind());
		}
		TimeLeft = FMath::Max(TimeLeft, 45.0f);
		if (Marker)
		{
			Marker->SetActorLocation(FVector(Spot.X, Spot.Y, 1100.0));
			Marker->SetActorHiddenInGame(false);
		}
		if (!GangId.IsNone())
		{
			// Seeing them at work is how the detective learns the gang exists.
			if (UUOGameInstance* SeenInstance = GetGameInstance<UUOGameInstance>())
			{
				SeenInstance->RecordDiscovery(FName(*FString::Printf(TEXT("gang_%s_met"), *GangId.ToString())));
			}
			if (TurfOf.IsEmpty())
			{
				PlayerController->ShowMessage(
					FText::FromString(FString::Printf(TEXT("%s: SHAKEDOWN"), *GangName.ToUpper())),
					FText::FromString(Type.Seen), 9.0f);
			}
			else
			{
				PlayerController->ShowMessage(
					FText::FromString(FString::Printf(TEXT("%s: MOVING IN"), *GangName.ToUpper())),
					FText::FromString(FString::Printf(TEXT("These were %s streets a month ago. Not any more. %s"), *TurfOf, Type.Seen)),
					10.0f);
			}
		}
		else
		{
			PlayerController->ShowMessage(FText::FromString(Type.Title), FText::FromString(Type.Seen), 9.0f);
		}
	}

	bool bAllDefeated = true;
	bool bAnyBusy = false;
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
		bAnyBusy = bAnyBusy || Enemy->GetEnemyState() == EUOEnemyState::Fighting || Enemy->GetEnemyState() == EUOEnemyState::Surrendered;
	}

	if (bAllDefeated)
	{
		End(true, true);
		return;
	}
	if (bWiped)
	{
		End(false, false);
		return;
	}

	TimeLeft -= DeltaSeconds;
	if (TimeLeft <= 0.0f && !bAnyBusy)
	{
		End(false, bNoticed);
	}
}
