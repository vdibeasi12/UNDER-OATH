#include "World/UOAmbientLife.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Player/UOPlayerController.h"
#include "Components/TextRenderComponent.h"
#include "Core/UODataFiles.h"
#include "Core/UOGameInstance.h"
#include "Dom/JsonObject.h"
#include "Engine/TextRenderActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Vehicles/UOVehicle.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"
#include "UnderOath.h"
#include "World/UOPlaceholderMaterial.h"

namespace
{
	FIntPoint AmbientJunctionKey(const FVector2D& Point)
	{
		return FIntPoint(FMath::RoundToInt32(static_cast<float>(Point.X) / 100.0f), FMath::RoundToInt32(static_cast<float>(Point.Y) / 100.0f));
	}

	const FVector AmbientCarBodySize(440.0, 185.0, 70.0);
	const FVector AmbientCarCabinSize(220.0, 168.0, 55.0);
	const FVector AmbientPedBodySize(42.0, 30.0, 150.0);
	const FVector AmbientPedHeadSize(24.0, 22.0, 26.0);
}

namespace
{
	void AmbientReadLines(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, TArray<FString>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Json.IsValid() && Json->TryGetArrayField(Field, Items) && Items)
		{
			for (const TSharedPtr<FJsonValue>& Item : *Items)
			{
				FString Line;
				if (Item.IsValid() && Item->TryGetString(Line) && !Line.IsEmpty())
				{
					Out.Add(Line);
				}
			}
		}
	}
}

bool FUOPedestrianType::ParseJson(const FString& JsonText, FUOPedestrianType& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUOPedestrianType();

	FString TypeId;
	FString TypeName;
	Root->TryGetStringField(TEXT("id"), TypeId);
	Root->TryGetStringField(TEXT("name"), TypeName);
	if (TypeId.IsEmpty() || TypeName.IsEmpty())
	{
		OutError = TEXT("a pedestrian type needs \"id\" and \"name\"");
		return false;
	}
	Out.Id = FName(*TypeId);
	Out.Name = FText::FromString(TypeName);

	const TArray<TSharedPtr<FJsonValue>>* ColorItems = nullptr;
	if (Root->TryGetArrayField(TEXT("color"), ColorItems) && ColorItems && ColorItems->Num() >= 3)
	{
		Out.Color = FLinearColor(
			static_cast<float>((*ColorItems)[0]->AsNumber()),
			static_cast<float>((*ColorItems)[1]->AsNumber()),
			static_cast<float>((*ColorItems)[2]->AsNumber()));
	}

	double Number = 0.0;
	if (Root->TryGetNumberField(TEXT("speed_min"), Number)) { Out.SpeedMin = static_cast<float>(Number); }
	if (Root->TryGetNumberField(TEXT("speed_max"), Number)) { Out.SpeedMax = static_cast<float>(Number); }
	if (Root->TryGetNumberField(TEXT("height"), Number)) { Out.Height = static_cast<float>(Number); }
	if (Root->TryGetNumberField(TEXT("weight"), Number)) { Out.Weight = FMath::RoundToInt32(static_cast<float>(Number)); }
	Out.SpeedMin = FMath::Clamp(Out.SpeedMin, 20.0f, 600.0f);
	Out.SpeedMax = FMath::Clamp(Out.SpeedMax, Out.SpeedMin, 600.0f);
	Out.Height = FMath::Clamp(Out.Height, 0.6f, 1.4f);
	Out.Weight = FMath::Clamp(Out.Weight, 1, 1000);

	FString MannerName = TEXT("polite");
	Root->TryGetStringField(TEXT("manner"), MannerName);
	if (MannerName.Equals(TEXT("polite"), ESearchCase::IgnoreCase)) { Out.Manner = EUOPedestrianManner::Polite; }
	else if (MannerName.Equals(TEXT("stubborn"), ESearchCase::IgnoreCase)) { Out.Manner = EUOPedestrianManner::Stubborn; }
	else if (MannerName.Equals(TEXT("nervous"), ESearchCase::IgnoreCase)) { Out.Manner = EUOPedestrianManner::Nervous; }
	else if (MannerName.Equals(TEXT("oblivious"), ESearchCase::IgnoreCase)) { Out.Manner = EUOPedestrianManner::Oblivious; }
	else
	{
		OutError = FString::Printf(TEXT("unknown manner \"%s\" (use polite, stubborn, nervous or oblivious)"), *MannerName);
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* DistrictItems = nullptr;
	if (Root->TryGetArrayField(TEXT("districts"), DistrictItems) && DistrictItems)
	{
		for (const TSharedPtr<FJsonValue>& Item : *DistrictItems)
		{
			const FString DistrictName = Item.IsValid() ? Item->AsString() : FString();
			if (!DistrictName.IsEmpty())
			{
				Out.Districts.Add(FName(*DistrictName.ToLower()));
			}
		}
	}
	Root->TryGetBoolField(TEXT("stands"), Out.bStands);

	FString DialogueName;
	if (Root->TryGetStringField(TEXT("dialogue"), DialogueName) && !DialogueName.IsEmpty())
	{
		Out.Dialogue = FName(*DialogueName);
	}

	const TSharedPtr<FJsonObject>* Lines = nullptr;
	if (Root->TryGetObjectField(TEXT("lines"), Lines) && Lines && Lines->IsValid())
	{
		AmbientReadLines(*Lines, TEXT("bump"), Out.BumpLines);
		AmbientReadLines(*Lines, TEXT("car"), Out.CarLines);
		AmbientReadLines(*Lines, TEXT("passing"), Out.PassingLines);
	}
	return true;
}

AUOPedestrianProxy::AUOPedestrianProxy()
{
	PrimaryActorTick.bCanEverTick = false;

	// Overlap only: it must be found by the interaction search without blocking anyone.
	Touch = CreateDefaultSubobject<USphereComponent>(TEXT("Touch"));
	Touch->InitSphereRadius(60.0f);
	Touch->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Touch->SetCanEverAffectNavigation(false);
	SetRootComponent(Touch);
}

FText AUOPedestrianProxy::GetInteractionPrompt_Implementation() const
{
	return FText::Format(FText::FromString(TEXT("Stop the {0}")), KindName);
}

bool AUOPedestrianProxy::CanInteract_Implementation(AActor* Interactor) const
{
	return PedestrianIndex != INDEX_NONE && !DialogueId.IsNone();
}

void AUOPedestrianProxy::Interact_Implementation(AActor* Interactor)
{
	const APawn* InteractingPawn = Cast<APawn>(Interactor);
	AUOPlayerController* PlayerController = InteractingPawn ? Cast<AUOPlayerController>(InteractingPawn->GetController()) : nullptr;
	if (!PlayerController || PedestrianIndex == INDEX_NONE || DialogueId.IsNone())
	{
		return;
	}

	if (AUOAmbientLife* LifeActor = Life.Get())
	{
		LifeActor->HoldPedestrian(PedestrianIndex);
	}
	PlayerController->StartDialogue(DialogueId);
}

void AUOAmbientLife::HoldPedestrian(int32 PedestrianIndex)
{
	HeldPedestrian = PedestrianIndex;
	HeldSince = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

bool AUOAmbientLife::FindNearestCar(const FVector2D& From, float MaxRange, int32& OutCar, int32& OutIdentity, int32& OutSegment) const
{
	OutCar = INDEX_NONE;
	double Best = static_cast<double>(MaxRange) * static_cast<double>(MaxRange);
	for (int32 Index = 0; Index < Traffic.Num(); ++Index)
	{
		const FAgent& Agent = Traffic[Index];
		if (Agent.Segment == INDEX_NONE)
		{
			continue;
		}
		FVector2D Direction;
		const double Range = FVector2D::DistSquared(PositionOf(Agent, Direction), From);
		if (Range < Best)
		{
			Best = Range;
			OutCar = Index;
			OutIdentity = Agent.Identity;
			OutSegment = Agent.Segment;
		}
	}
	return OutCar != INDEX_NONE;
}

void AUOAmbientLife::RemoveCar(int32 CarIndex)
{
	if (!Traffic.IsValidIndex(CarIndex))
	{
		return;
	}
	Traffic[CarIndex].Segment = INDEX_NONE;
	const FTransform OutOfSight(FRotator::ZeroRotator, FVector(0.0, 0.0, -5000.0), FVector(0.01, 0.01, 0.01));
	CarBodies->UpdateInstanceTransform(CarIndex, OutOfSight, true, true, true);
	CarCabins->UpdateInstanceTransform(CarIndex, OutOfSight, true, true, true);
}

float FUORoadSafety::NudgeTowardRoad(float Lateral, float RoadWidth)
{
	return FMath::Max(Lateral - 90.0f, KerbLine(RoadWidth));
}

bool FUORoadSafety::IsStruck(float CarSpeed, float Range)
{
	// Slower than about 15 mph, people get out of the way or are only shoved.
	return CarSpeed >= 700.0f && Range <= 150.0f;
}

void FUORoadSafety::Penalty(bool bSirenOn, int32& OutPublicReputation, int32& OutInternalAffairs, int32& OutIntegrity)
{
	OutPublicReputation = bSirenOn ? -3 : -5;
	OutInternalAffairs = bSirenOn ? 2 : 4;
	OutIntegrity = bSirenOn ? 0 : -2;
}

void AUOAmbientLife::ReportGunshot(const UObject* WorldContext, const FVector& Location)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}
	for (TActorIterator<AUOAmbientLife> It(World); It; ++It)
	{
		It->PanicUntil = World->GetTimeSeconds() + 9.0;
		It->PanicOrigin = FVector2D(Location.X, Location.Y);
	}
}

void AUOAmbientLife::LoadPedestrianTypes()
{
	PedestrianTypes.Reset();

	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Pedestrians"), Files);
	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOPedestrianType Parsed;
		FString Error;
		if (!FUOPedestrianType::ParseJson(File.Text, Parsed, Error))
		{
			UE_LOG(LogUnderOath, Warning, TEXT("Pedestrian file skipped (%s): %s: %s"), *File.Label, *File.Path, *Error);
			continue;
		}

		const int32 ExistingIndex = PedestrianTypes.IndexOfByPredicate([&Parsed](const FUOPedestrianType& Existing) { return Existing.Id == Parsed.Id; });
		if (ExistingIndex != INDEX_NONE)
		{
			PedestrianTypes[ExistingIndex] = MoveTemp(Parsed);
		}
		else
		{
			PedestrianTypes.Add(MoveTemp(Parsed));
		}
	}

	if (PedestrianTypes.Num() == 0)
	{
		// No data files: one plain kind, so the streets are not empty.
		FUOPedestrianType Plain;
		Plain.Id = TEXT("passer_by");
		Plain.Name = FText::FromString(TEXT("Passer-by"));
		Plain.BumpLines.Add(TEXT("Excuse me."));
		PedestrianTypes.Add(Plain);
	}
}

void AUOAmbientLife::Say(int32 PedestrianIndex, const TArray<FString>& Lines, double Now)
{
	if (Lines.Num() == 0 || Now < NextSpeechAllowed || !Pedestrians.IsValidIndex(PedestrianIndex))
	{
		return;
	}

	// Find a free caption, and do not let one person hold two.
	int32 FreeSlot = INDEX_NONE;
	for (int32 Slot = 0; Slot < Speeches.Num(); ++Slot)
	{
		if (Speeches[Slot].Until > Now && Speeches[Slot].Pedestrian == PedestrianIndex)
		{
			return;
		}
		if (Speeches[Slot].Until <= Now && FreeSlot == INDEX_NONE)
		{
			FreeSlot = Slot;
		}
	}
	if (FreeSlot == INDEX_NONE || !SpeechActors.IsValidIndex(FreeSlot) || !SpeechActors[FreeSlot])
	{
		return;
	}

	const FString& Line = Lines[Random.RandRange(0, Lines.Num() - 1)];
	if (UTextRenderComponent* TextComponent = SpeechActors[FreeSlot]->GetTextRender())
	{
		TextComponent->SetText(FText::FromString(Line));
	}
	SpeechActors[FreeSlot]->SetActorHiddenInGame(false);

	Speeches[FreeSlot].Pedestrian = PedestrianIndex;
	Speeches[FreeSlot].Until = Now + 2.2 + Line.Len() * 0.05;
	Pedestrians[PedestrianIndex].QuietUntil = Now + Random.FRandRange(9.0f, 16.0f);
	NextSpeechAllowed = Now + 0.7;
}

AUOAmbientLife::AUOAmbientLife()
{
	PrimaryActorTick.bCanEverTick = true;

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SceneRoot->SetMobility(EComponentMobility::Movable);
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		CubeMesh = CubeFinder.Object;
	}

	const auto MakeBatch = [this, SceneRoot](const TCHAR* Name, bool bSolid)
	{
		UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
		Component->SetupAttachment(SceneRoot);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCanEverAffectNavigation(false);
		Component->SetCastShadow(false);
		if (bSolid)
		{
			Component->SetCollisionProfileName(TEXT("BlockAllDynamic"));
		}
		else
		{
			Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
		if (CubeFinder.Succeeded())
		{
			Component->SetStaticMesh(CubeFinder.Object);
		}
		return Component;
	};

	PedestrianHeads = MakeBatch(TEXT("PedestrianHeads"), false);
	CarBodies = MakeBatch(TEXT("CarBodies"), true);
	CarCabins = MakeBatch(TEXT("CarCabins"), false);

	Random.Initialize(2718);

	PanicLines.Add(TEXT("Shots! Somebody's shooting!"));
	PanicLines.Add(TEXT("Get down! Get down!"));
	PanicLines.Add(TEXT("Run!"));
	PanicLines.Add(TEXT("Oh my God!"));
	PanicLines.Add(TEXT("Call somebody!"));
}

float AUOAmbientLife::SegmentLength(int32 SegmentIndex) const
{
	return Segments.IsValidIndex(SegmentIndex) ? static_cast<float>(FVector2D::Distance(Segments[SegmentIndex].A, Segments[SegmentIndex].B)) : 0.0f;
}

void AUOAmbientLife::Setup(const TArray<FUORoadSegment>& InSegments)
{
	Segments = InSegments;
	Junctions.Reset();
	for (int32 Index = 0; Index < Segments.Num(); ++Index)
	{
		Junctions.FindOrAdd(AmbientJunctionKey(Segments[Index].A)).Add(Index);
		Junctions.FindOrAdd(AmbientJunctionKey(Segments[Index].B)).Add(Index);
	}

	// One mesh batch per kind of pedestrian, so each kind has its own clothes colour.
	LoadPedestrianTypes();
	PedestrianBodies.Reset();
	int32 TotalWeight = 0;
	for (const FUOPedestrianType& Type : PedestrianTypes)
	{
		UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetStaticMesh(CubeMesh);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCastShadow(false);
		Component->SetCanEverAffectNavigation(false);
		Component->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
		Component->RegisterComponent();
		UOPlaceholderMaterial::Tint(Component, Type.Color);
		PedestrianBodies.Add(Component);
		TotalWeight += Type.Weight;
	}
	UOPlaceholderMaterial::Tint(PedestrianHeads, FLinearColor(0.75f, 0.6f, 0.5f));

	PedestrianLegs = NewObject<UInstancedStaticMeshComponent>(this);
	PedestrianLegs->SetMobility(EComponentMobility::Movable);
	PedestrianLegs->SetStaticMesh(CubeMesh);
	PedestrianLegs->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PedestrianLegs->SetCastShadow(false);
	PedestrianLegs->SetCanEverAffectNavigation(false);
	PedestrianLegs->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepRelativeTransform);
	PedestrianLegs->RegisterComponent();
	UOPlaceholderMaterial::Tint(PedestrianLegs, FLinearColor(0.08f, 0.08f, 0.1f));
	UOPlaceholderMaterial::Tint(CarBodies, FLinearColor(0.45f, 0.47f, 0.5f));
	UOPlaceholderMaterial::Tint(CarCabins, FLinearColor(0.03f, 0.04f, 0.05f));

	if (Segments.Num() == 0)
	{
		return;
	}

	// Everyone starts parked far below the map and is placed on the first tick,
	// once the player exists.
	const FTransform Hidden(FRotator::ZeroRotator, FVector(0.0, 0.0, -5000.0), FVector(0.01));

	Pedestrians.SetNum(FMath::Max(PedestrianCount, 0));
	for (int32 Index = 0; Index < Pedestrians.Num(); ++Index)
	{
		// Pick a kind by weight.
		int32 Roll = Random.RandRange(0, FMath::Max(TotalWeight - 1, 0));
		int32 TypeIndex = 0;
		for (; TypeIndex < PedestrianTypes.Num() - 1; ++TypeIndex)
		{
			Roll -= PedestrianTypes[TypeIndex].Weight;
			if (Roll < 0)
			{
				break;
			}
		}

		Pedestrians[Index].Type = TypeIndex;
		// Three instances in the kind's own colour: the torso, then the two arms.
		Pedestrians[Index].TypeSlot = PedestrianBodies[TypeIndex]->AddInstance(Hidden);
		PedestrianBodies[TypeIndex]->AddInstance(Hidden);
		PedestrianBodies[TypeIndex]->AddInstance(Hidden);
		PedestrianHeads->AddInstance(Hidden);
		PedestrianLegs->AddInstance(Hidden);
		PedestrianLegs->AddInstance(Hidden);
	}

	// The stand-in that lets the detective stop whoever is nearest.
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Proxy = GetWorld() ? GetWorld()->SpawnActor<AUOPedestrianProxy>(AUOPedestrianProxy::StaticClass(), FTransform(FVector(0.0, 0.0, -5000.0)), Params) : nullptr;
		if (Proxy)
		{
			Proxy->Life = this;
		}
	}

	// Captions for whoever is speaking.
	Speeches.SetNum(3);
	SpeechActors.Reset();
	for (int32 Slot = 0; Slot < Speeches.Num(); ++Slot)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ATextRenderActor* Caption = GetWorld() ? GetWorld()->SpawnActor<ATextRenderActor>(ATextRenderActor::StaticClass(), FTransform::Identity, Params) : nullptr;
		if (Caption)
		{
			if (UTextRenderComponent* TextComponent = Caption->GetTextRender())
			{
				TextComponent->SetMobility(EComponentMobility::Movable);
				TextComponent->SetHorizontalAlignment(EHTA_Center);
				TextComponent->SetVerticalAlignment(EVRTA_TextCenter);
				TextComponent->SetWorldSize(30.0f);
				TextComponent->SetTextRenderColor(FColor(255, 240, 190));
				TextComponent->SetCastShadow(false);
			}
			Caption->SetActorHiddenInGame(true);
		}
		SpeechActors.Add(Caption);
	}

	Traffic.SetNum(FMath::Max(TrafficCount, 0));
	for (int32 Index = 0; Index < Traffic.Num(); ++Index)
	{
		CarBodies->AddInstance(Hidden);
		CarCabins->AddInstance(Hidden);
	}

	bReady = true;
	UE_LOG(LogUnderOath, Log, TEXT("Ambient life: %d pedestrians of %d kinds and %d cars over %d road segments."), Pedestrians.Num(), PedestrianTypes.Num(), Traffic.Num(), Segments.Num());
}

bool AUOAmbientLife::PlaceNear(FAgent& Agent, const FVector2D& Around, float MinRange, float MaxRange, bool bTrafficOnly)
{
	// Try a handful of random roads and take the first that is the right distance away.
	for (int32 Attempt = 0; Attempt < 40; ++Attempt)
	{
		const int32 SegmentIndex = Random.RandRange(0, Segments.Num() - 1);
		const FUORoadSegment& Segment = Segments[SegmentIndex];
		if (bTrafficOnly && !Segment.bTraffic)
		{
			continue;
		}

		// Some kinds of people keep to their own parts of town.
		const FUOPedestrianType* Kind = !bTrafficOnly && PedestrianTypes.Num() > 0 ? &PedestrianTypes[FMath::Clamp(Agent.Type, 0, PedestrianTypes.Num() - 1)] : nullptr;
		if (Kind && Kind->Districts.Num() > 0 && !Kind->Districts.Contains(FUOCityBuilder::DistrictAt((Segment.A + Segment.B) * 0.5)))
		{
			continue;
		}

		const float Length = SegmentLength(SegmentIndex);
		// Someone holding a corner stands near the end of the street, by the junction.
		const float Along = Kind && Kind->bStands
			? (Random.RandRange(0, 1) == 0 ? FMath::Min(Length * 0.5f, 350.0f) : FMath::Max(Length * 0.5f, Length - 350.0f))
			: Random.FRandRange(0.0f, Length);
		const FVector2D Point = FMath::Lerp(Segment.A, Segment.B, Length > 1.0f ? Along / Length : 0.0f);
		const float Range = static_cast<float>(FVector2D::Distance(Point, Around));
		if (Range < MinRange || Range > MaxRange)
		{
			continue;
		}

		Agent.Segment = SegmentIndex;
		Agent.bForward = Random.RandRange(0, 1) == 0;
		Agent.Distance = Agent.bForward ? Along : Length - Along;
		Agent.Dodge = 0.0f;
		if (bTrafficOnly)
		{
			Agent.CruiseSpeed = Random.FRandRange(850.0f, 1350.0f);
			Agent.Lateral = Segment.Width * 0.25f;
		}
		else
		{
			const FUOPedestrianType& Type = PedestrianTypes[FMath::Clamp(Agent.Type, 0, PedestrianTypes.Num() - 1)];
			Agent.CruiseSpeed = Type.bStands ? 0.0f : Random.FRandRange(Type.SpeedMin, Type.SpeedMax);
			Agent.Lateral = Segment.Width * 0.5f + Random.FRandRange(90.0f, 230.0f);
		}
		Agent.Speed = Agent.CruiseSpeed;
		Agent.bHemmedIn = false;
		Agent.Identity = Random.RandRange(1, 2000000000);
		return true;
	}
	return false;
}

void AUOAmbientLife::Advance(FAgent& Agent, float Step, bool bTrafficOnly)
{
	Agent.Distance += Step;

	const float Length = SegmentLength(Agent.Segment);
	if (Agent.Distance < Length)
	{
		return;
	}

	// At a junction: carry on along any other road that meets here.
	const FUORoadSegment& Current = Segments[Agent.Segment];
	const FVector2D Junction = Agent.bForward ? Current.B : Current.A;

	TArray<int32, TInlineAllocator<4>> Options;
	if (const TArray<int32>* Meeting = Junctions.Find(AmbientJunctionKey(Junction)))
	{
		for (const int32 Candidate : *Meeting)
		{
			if (Candidate != Agent.Segment && (!bTrafficOnly || Segments[Candidate].bTraffic))
			{
				Options.Add(Candidate);
			}
		}
	}

	if (Options.Num() == 0)
	{
		// Dead end: turn round.
		Agent.bForward = !Agent.bForward;
		Agent.Distance = 0.0f;
		return;
	}

	const int32 Next = Options[Random.RandRange(0, Options.Num() - 1)];
	Agent.bForward = AmbientJunctionKey(Segments[Next].A) == AmbientJunctionKey(Junction);
	Agent.Segment = Next;
	Agent.Distance = 0.0f;
	if (bTrafficOnly)
	{
		Agent.Lateral = Segments[Next].Width * 0.25f;
	}
	else
	{
		Agent.Lateral = Segments[Next].Width * 0.5f + Random.FRandRange(90.0f, 230.0f);
	}
}

FVector2D AUOAmbientLife::PositionOf(const FAgent& Agent, FVector2D& OutDirection) const
{
	const FUORoadSegment& Segment = Segments[Agent.Segment];
	const FVector2D From = Agent.bForward ? Segment.A : Segment.B;
	const FVector2D To = Agent.bForward ? Segment.B : Segment.A;

	OutDirection = (To - From).GetSafeNormal();
	if (OutDirection.IsNearlyZero())
	{
		OutDirection = FVector2D(1.0, 0.0);
	}

	// North is +X and east is +Y, so the right of travel is the direction turned 90 degrees clockwise.
	const FVector2D Right(-OutDirection.Y, OutDirection.X);
	return From + OutDirection * Agent.Distance + Right * (Agent.Lateral + Agent.Dodge);
}

void AUOAmbientLife::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!bReady || !PlayerPawn || DeltaSeconds <= 0.0f)
	{
		return;
	}

	const FVector PlayerLocation3D = PlayerPawn->GetActorLocation();
	const FVector2D PlayerLocation(PlayerLocation3D.X, PlayerLocation3D.Y);
	const float Step = FMath::Min(DeltaSeconds, 0.1f);
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	const AUOVehicle* PlayerVehicle = Cast<AUOVehicle>(PlayerPawn);
	const bool bPlayerDriving = PlayerVehicle != nullptr;
	const bool bSirenNear = PlayerVehicle && PlayerVehicle->IsSirenOn();
	const float PlayerSpeed = bPlayerDriving ? FMath::Abs(PlayerVehicle->GetForwardSpeed()) : static_cast<float>(PlayerPawn->GetVelocity().Size2D());

	// Someone the detective stopped stays put while they talk, and for a moment after.
	const AUOPlayerController* DetectiveController = Cast<AUOPlayerController>(PlayerPawn->GetController());
	if (HeldPedestrian != INDEX_NONE && Now > HeldSince + 1.0 && (!DetectiveController || !DetectiveController->IsModalOpen()))
	{
		HeldPedestrian = INDEX_NONE;
	}

	int32 NearestPedestrian = INDEX_NONE;
	float NearestRange = 230.0f;
	FVector2D NearestPosition = FVector2D::ZeroVector;

	// ---- Pedestrians
	for (int32 Index = 0; Index < Pedestrians.Num(); ++Index)
	{
		FAgent& Agent = Pedestrians[Index];

		FVector2D Direction;
		FVector2D Position = Agent.Segment == INDEX_NONE ? FVector2D(1.0e9, 1.0e9) : PositionOf(Agent, Direction);
		if (Agent.Segment == INDEX_NONE || FVector2D::Distance(Position, PlayerLocation) > PedestrianRange * 1.25f)
		{
			// Recycle a few per frame, not all at once.
			if (Index % 6 != RecycleCursor % 6 || !PlaceNear(Agent, PlayerLocation, Agent.Segment == INDEX_NONE ? 600.0f : PedestrianRange * 0.45f, PedestrianRange, false))
			{
				continue;
			}
			Position = PositionOf(Agent, Direction);
		}

		const FUOPedestrianType& Type = PedestrianTypes[FMath::Clamp(Agent.Type, 0, PedestrianTypes.Num() - 1)];
		const float PlayerRange = static_cast<float>(FVector2D::Distance(Position, PlayerLocation));
		const bool bNear = PlayerRange < 330.0f;
		const bool bCarClose = bPlayerDriving && PlayerSpeed > 300.0f && PlayerRange < 650.0f;

		// Hit by the detective's car. They are taken off the street, and it goes on the record.
		if (bPlayerDriving && Index != HeldPedestrian && Now >= NextHitAllowed && FUORoadSafety::IsStruck(PlayerSpeed, PlayerRange))
		{
			NextHitAllowed = Now + 1.5;
			Agent.Segment = INDEX_NONE;
			Agent.Dodge = 0.0f;
			const FTransform OutOfSight(FRotator::ZeroRotator, FVector(Position.X, Position.Y, -5000.0), FVector(0.01, 0.01, 0.01));
			if (PedestrianBodies.IsValidIndex(Agent.Type) && PedestrianBodies[Agent.Type])
			{
				PedestrianBodies[Agent.Type]->UpdateInstanceTransform(Agent.TypeSlot, OutOfSight, true, false, true);
				PedestrianBodies[Agent.Type]->UpdateInstanceTransform(Agent.TypeSlot + 1, OutOfSight, true, false, true);
				PedestrianBodies[Agent.Type]->UpdateInstanceTransform(Agent.TypeSlot + 2, OutOfSight, true, false, true);
			}
			PedestrianHeads->UpdateInstanceTransform(Index, OutOfSight, true, false, true);
			PedestrianLegs->UpdateInstanceTransform(Index * 2, OutOfSight, true, false, true);
			PedestrianLegs->UpdateInstanceTransform(Index * 2 + 1, OutOfSight, true, false, true);

			// Everyone nearby saw it.
			PanicUntil = Now + 6.0;
			PanicOrigin = Position;

			int32 PublicLoss = 0;
			int32 InternalAffairsGain = 0;
			int32 IntegrityLoss = 0;
			FUORoadSafety::Penalty(bSirenNear, PublicLoss, InternalAffairsGain, IntegrityLoss);
			if (UUOGameInstance* HitGameInstance = GetGameInstance<UUOGameInstance>())
			{
				HitGameInstance->RecordDiscovery(TEXT("road_hit_pedestrian"));
				HitGameInstance->ModifyReputation(EUOReputationStat::PublicReputation, PublicLoss);
				HitGameInstance->ModifyReputation(EUOReputationStat::InternalAffairsSuspicion, InternalAffairsGain);
				HitGameInstance->ModifyReputation(EUOReputationStat::PoliceIntegrity, IntegrityLoss);
			}
			if (AUOPlayerController* HitController = Cast<AUOPlayerController>(PlayerPawn->GetController()))
			{
				HitController->ShowMessage(
					FText::FromString(TEXT("YOU HIT SOMEBODY")),
					FText::Format(
						FText::FromString(bSirenNear
							? TEXT("The {0} went over the bonnet. An ambulance is on its way. You were running lights and siren, and Internal Affairs will still want a statement.")
							: TEXT("The {0} went over the bonnet. An ambulance is on its way, a dozen people saw the car, and Internal Affairs will want to know why you were driving like that.")),
						Type.Name),
					8.0f);
			}
			continue;
		}

		// Lights and siren clear the pavement edge for a long way ahead.
		const bool bSirenClose = bSirenNear && PlayerRange < FUORoadSafety::SirenClearRange();

		// How this kind of person reacts to someone in their way.
		float WantedDodge = 0.0f;
		float Pace = 1.0f;
		if (bSirenClose)
		{
			WantedDodge = 330.0f;
			Pace = 1.6f;
		}
		else if (bCarClose)
		{
			// Everybody gets out of the way of a car.
			WantedDodge = 260.0f;
			Pace = Type.Manner == EUOPedestrianManner::Stubborn ? 1.0f : 2.0f;
		}
		else if (bNear && !bPlayerDriving)
		{
			switch (Type.Manner)
			{
			case EUOPedestrianManner::Polite:
				WantedDodge = 150.0f;
				break;
			case EUOPedestrianManner::Nervous:
				WantedDodge = 240.0f;
				Pace = 2.2f;
				break;
			case EUOPedestrianManner::Stubborn:
				// Stands their ground while you are right on top of them.
				Pace = PlayerRange < 170.0f ? 0.0f : 0.6f;
				break;
			default:
				break;
			}
		}
		if (Index == HeldPedestrian)
		{
			WantedDodge = Agent.Dodge;
			Pace = 0.0f;
		}
		if (!bPlayerDriving && PlayerRange < NearestRange && !Type.Dialogue.IsNone())
		{
			NearestRange = PlayerRange;
			NearestPedestrian = Index;
			NearestPosition = Position;
		}

		// Gunfire nearby overrides manners: everyone runs for the walls.
		const bool bPanicking = Index != HeldPedestrian && Now < PanicUntil && FVector2D::Distance(Position, PanicOrigin) < 4000.0;
		if (bPanicking)
		{
			WantedDodge = 320.0f;
			Pace = 2.8f;
			if (Now >= Agent.QuietUntil && Random.RandRange(0, 40) == 0)
			{
				Say(Index, PanicLines, Now);
			}
		}

		// Nobody steps back into a wall. Every few frames each person checks whether they are standing inside
		// something solid, and if so moves in toward the road and stays there for the rest of their walk.
		if ((Index + static_cast<int32>(GFrameCounter % 10)) % 10 == 0)
		{
			const FCollisionShape Body = FCollisionShape::MakeSphere(30.0f);
			if (GetWorld()->OverlapAnyTestByObjectType(FVector(Position.X, Position.Y, 95.0), FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Body))
			{
				Agent.bHemmedIn = true;
				Agent.Lateral = FUORoadSafety::NudgeTowardRoad(Agent.Lateral, Segments[Agent.Segment].Width);
				Agent.Dodge = FMath::Min(Agent.Dodge, 0.0f);
			}
		}
		if (Agent.bHemmedIn)
		{
			WantedDodge = FMath::Min(WantedDodge, 0.0f);
		}

		Agent.Dodge = FMath::FInterpTo(Agent.Dodge, WantedDodge, Step, 5.0f);

		// What they say about it.
		if (Now >= Agent.QuietUntil)
		{
			if (bCarClose)
			{
				Say(Index, Type.CarLines, Now);
			}
			else if (!bPlayerDriving && PlayerRange < 135.0f)
			{
				Say(Index, Type.BumpLines, Now);
			}
			else if (!bPlayerDriving && bNear && !Agent.bPlayerWasNear && Random.RandRange(0, 3) == 0)
			{
				Say(Index, Type.PassingLines, Now);
			}
		}
		Agent.bPlayerWasNear = bNear;

		Advance(Agent, Agent.CruiseSpeed * Pace * Step, false);
		Position = PositionOf(Agent, Direction);

		const FRotator Facing(0.0f, FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Direction.Y), static_cast<float>(Direction.X))), 0.0f);
		// A person in five boxes and a head: two legs, a torso and two arms. The limbs swing with each stride.
		const float Tall = Type.Height;
		const float HipZ = 84.0f * Tall;
		const float ShoulderZ = 146.0f * Tall;
		const float BodyHeight = 150.0f * Tall;
		const bool bWalking = Pace > 0.0f && Agent.CruiseSpeed > 0.0f;
		const float Stride = bWalking ? FMath::Sin(Agent.Distance / 30.0f) * 26.0f : 0.0f;
		const FVector Feet(Position.X, Position.Y, 0.0);

		const auto LimbTransform = [&Facing, &Feet](float Side, float PivotZ, float Length, float Thickness, float PitchDegrees)
		{
			const FRotator Swung(PitchDegrees, Facing.Yaw, 0.0f);
			const FVector Pivot = Feet + Facing.RotateVector(FVector(0.0, Side, PivotZ));
			return FTransform(Swung, Pivot + Swung.RotateVector(FVector(0.0, 0.0, -Length * 0.5)), FVector(Thickness, Thickness, Length) / 100.0);
		};

		if (PedestrianBodies.IsValidIndex(Agent.Type) && PedestrianBodies[Agent.Type])
		{
			UInstancedStaticMeshComponent* Batch = PedestrianBodies[Agent.Type];
			Batch->UpdateInstanceTransform(Agent.TypeSlot,
				FTransform(Facing, FVector(Position.X, Position.Y, HipZ + 33.0f * Tall), FVector(22.0, 38.0, 66.0 * Tall) / 100.0), true, false, true);
			Batch->UpdateInstanceTransform(Agent.TypeSlot + 1, LimbTransform(-25.0f, ShoulderZ, 58.0f * Tall, 11.0f, -Stride * 0.8f), true, false, true);
			Batch->UpdateInstanceTransform(Agent.TypeSlot + 2, LimbTransform(25.0f, ShoulderZ, 58.0f * Tall, 11.0f, Stride * 0.8f), true, false, true);
		}
		PedestrianLegs->UpdateInstanceTransform(Index * 2, LimbTransform(-10.0f, HipZ, HipZ, 15.0f, Stride), true, false, true);
		PedestrianLegs->UpdateInstanceTransform(Index * 2 + 1, LimbTransform(10.0f, HipZ, HipZ, 15.0f, -Stride), true, false, true);
		PedestrianHeads->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, BodyHeight + AmbientPedHeadSize.Z * 0.5), AmbientPedHeadSize / 100.0), true, false, true);
	}

	for (UInstancedStaticMeshComponent* Component : PedestrianBodies)
	{
		if (Component)
		{
			Component->MarkRenderStateDirty();
		}
	}
	PedestrianHeads->MarkRenderStateDirty();
	PedestrianLegs->MarkRenderStateDirty();

	// ---- Traffic
	for (int32 Index = 0; Index < Traffic.Num(); ++Index)
	{
		FAgent& Agent = Traffic[Index];

		FVector2D Direction;
		FVector2D Position = Agent.Segment == INDEX_NONE ? FVector2D(1.0e9, 1.0e9) : PositionOf(Agent, Direction);
		if (Agent.Segment == INDEX_NONE || FVector2D::Distance(Position, PlayerLocation) > TrafficRange * 1.25f)
		{
			if (Index % 6 != RecycleCursor % 6 || !PlaceNear(Agent, PlayerLocation, TrafficRange * 0.3f, TrafficRange, true))
			{
				continue;
			}
			Position = PositionOf(Agent, Direction);
		}

		// Brake for the player, or for another car, if it is just ahead in this lane.
		bool bBlocked = false;
		{
			const FVector2D ToPlayer = PlayerLocation - Position;
			const float Ahead = static_cast<float>(FVector2D::DotProduct(ToPlayer, Direction));
			const float Sideways = static_cast<float>(FMath::Abs(FVector2D::CrossProduct(Direction, ToPlayer)));
			bBlocked = Ahead > 0.0f && Ahead < 1100.0f && Sideways < 260.0f;
		}
		for (int32 OtherIndex = 0; OtherIndex < Traffic.Num() && !bBlocked; ++OtherIndex)
		{
			const FAgent& Other = Traffic[OtherIndex];
			if (OtherIndex == Index || Other.Segment == INDEX_NONE)
			{
				continue;
			}
			FVector2D OtherDirection;
			const FVector2D ToOther = PositionOf(Other, OtherDirection) - Position;
			const float Ahead = static_cast<float>(FVector2D::DotProduct(ToOther, Direction));
			const float Sideways = static_cast<float>(FMath::Abs(FVector2D::CrossProduct(Direction, ToOther)));
			bBlocked = Ahead > 0.0f && Ahead < 800.0f && Sideways < 220.0f;
		}

		// Lights and siren: pull over to the kerb and stop until it has gone by.
		const bool bYield = bSirenNear && FUOSirenMath::TrafficYields(static_cast<float>(FVector2D::Distance(Position, PlayerLocation)));
		Agent.Dodge = FMath::FInterpConstantTo(Agent.Dodge, bYield ? FUOSirenMath::PullOverDistance() : 0.0f, Step, 260.0f);
		bBlocked = bBlocked || bYield;

		Agent.Speed = FMath::FInterpConstantTo(Agent.Speed, bBlocked ? 0.0f : Agent.CruiseSpeed, Step, bBlocked ? 2600.0f : 700.0f);
		Advance(Agent, Agent.Speed * Step, true);
		Position = PositionOf(Agent, Direction);

		const FRotator Facing(0.0f, FMath::RadiansToDegrees(FMath::Atan2(static_cast<float>(Direction.Y), static_cast<float>(Direction.X))), 0.0f);
		CarBodies->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, 22.0 + AmbientCarBodySize.Z * 0.5), AmbientCarBodySize / 100.0), true, false, true);
		const FVector CabinOffset = Facing.RotateVector(FVector(-30.0, 0.0, 0.0));
		CarCabins->UpdateInstanceTransform(Index,
			FTransform(Facing, FVector(Position.X, Position.Y, 22.0 + AmbientCarBodySize.Z + AmbientCarCabinSize.Z * 0.5) + CabinOffset, AmbientCarCabinSize / 100.0), true, false, true);
	}

	CarBodies->MarkRenderStateDirty();
	CarCabins->MarkRenderStateDirty();

	// ---- Captions follow whoever is speaking and turn to face the camera.
	const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0);
	for (int32 Slot = 0; Slot < Speeches.Num(); ++Slot)
	{
		ATextRenderActor* Caption = SpeechActors.IsValidIndex(Slot) ? SpeechActors[Slot].Get() : nullptr;
		if (!Caption)
		{
			continue;
		}

		const FSpeech& Speech = Speeches[Slot];
		if (Speech.Until <= Now || !Pedestrians.IsValidIndex(Speech.Pedestrian) || Pedestrians[Speech.Pedestrian].Segment == INDEX_NONE)
		{
			Caption->SetActorHiddenInGame(true);
			continue;
		}

		FVector2D Direction;
		const FVector2D Position = PositionOf(Pedestrians[Speech.Pedestrian], Direction);
		const FVector CaptionLocation(Position.X, Position.Y, 235.0);
		FRotator Facing = FRotator::ZeroRotator;
		if (Camera)
		{
			Facing.Yaw = (Camera->GetCameraLocation() - CaptionLocation).Rotation().Yaw;
		}
		Caption->SetActorLocationAndRotation(CaptionLocation, Facing);
	}

	++RecycleCursor;
}
