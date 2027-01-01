#include "Interaction/UOInteractableActor.h"
#include "Figures/UOHumanFigureComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/UOGameInstance.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Player/UOPlayerController.h"
#include "UObject/ConstructorHelpers.h"
#include "World/UOPlaceholderMaterial.h"

AUOInteractableActor::AUOInteractableActor()
{
	// Ticks only while it has presence conditions to watch (or a subclass asks).
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	CubeMesh = CubeFinder.Object;
	CylinderMesh = CylinderFinder.Object;
	SphereMesh = SphereFinder.Object;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyMesh"));
	BodyMesh->SetupAttachment(SceneRoot);
	BodyMesh->SetMobility(EComponentMobility::Movable);
	BodyMesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	BodyMesh->SetStaticMesh(CubeMesh);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(SceneRoot);
	HeadMesh->SetMobility(EComponentMobility::Movable);
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetStaticMesh(SphereMesh);
	HeadMesh->SetVisibility(false);

	Figure = CreateDefaultSubobject<UUOHumanFigureComponent>(TEXT("Figure"));
	Figure->SetupAttachment(SceneRoot);
	Figure->SetFigureVisible(false);

	Prompt = FText::FromString(TEXT("Interact"));
}

void AUOInteractableActor::ConfigurePlaceholder(EUOPlaceholderShape Shape, const FVector& Size, const FLinearColor& Color)
{
	if (Shape == EUOPlaceholderShape::Person)
	{
		// Roughly 185 cm tall: a 150 cm body with a 35 cm head.
		BodyMesh->SetStaticMesh(CylinderMesh);
		BodyMesh->SetRelativeScale3D(FVector(0.6, 0.6, 1.5));
		BodyMesh->SetRelativeLocation(FVector(0.0, 0.0, 75.0));

		HeadMesh->SetStaticMesh(SphereMesh);
		HeadMesh->SetRelativeScale3D(FVector(0.35, 0.35, 0.35));
		HeadMesh->SetRelativeLocation(FVector(0.0, 0.0, 167.0));
		// The cylinder still stops the player walking through, but the figure is what is drawn.
		BodyMesh->SetVisibility(false);
		HeadMesh->SetVisibility(false);
		Figure->SetJacketColor(Color);
		Figure->SetFigureVisible(true);
	}
	else
	{
		BodyMesh->SetStaticMesh(CubeMesh);
		BodyMesh->SetRelativeScale3D(Size / 100.0);
		BodyMesh->SetRelativeLocation(FVector(0.0, 0.0, Size.Z * 0.5));
		BodyMesh->SetVisibility(true);
		HeadMesh->SetVisibility(false);
		Figure->SetFigureVisible(false);
	}

	UOPlaceholderMaterial::Tint(BodyMesh, Color);
}

void AUOInteractableActor::BeginPlay()
{
	Super::BeginPlay();
	UpdatePresence();
}

void AUOInteractableActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (PresentWhen.Num() > 0)
	{
		PresenceCountdown -= DeltaSeconds;
		if (PresenceCountdown <= 0.0f)
		{
			PresenceCountdown = 0.5f;
			UpdatePresence();
		}
	}
}

void AUOInteractableActor::SetPresentWhen(const TArray<FUOStateCondition>& Conditions)
{
	PresentWhen = Conditions;
	if (PresentWhen.Num() > 0)
	{
		SetActorTickEnabled(true);
	}
	UpdatePresence();
}

bool AUOInteractableActor::ShouldBePresent(const FUOPersistentState& State) const
{
	return FUOStateCondition::AllPass(PresentWhen, State);
}

void AUOInteractableActor::UpdatePresence()
{
	const UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>();
	const bool bShouldBePresent = GameInstance ? ShouldBePresent(GameInstance->GetState()) : true;
	if (bShouldBePresent != bPresent || IsHidden() == bShouldBePresent)
	{
		bPresent = bShouldBePresent;
		SetActorHiddenInGame(!bPresent);
		SetActorEnableCollision(bPresent);
	}
}

FText AUOInteractableActor::GetInteractionPrompt_Implementation() const
{
	return Prompt;
}

bool AUOInteractableActor::CanInteract_Implementation(AActor* Interactor) const
{
	return bPresent;
}

void AUOInteractableActor::Interact_Implementation(AActor* Interactor)
{
	if (!DiscoveryId.IsNone())
	{
		if (UUOGameInstance* GameInstance = GetGameInstance<UUOGameInstance>())
		{
			GameInstance->RecordDiscovery(DiscoveryId);
		}
	}

	const APawn* Pawn = Cast<APawn>(Interactor);
	AUOPlayerController* Controller = Pawn ? Cast<AUOPlayerController>(Pawn->GetController()) : nullptr;
	if (!Controller)
	{
		return;
	}

	if (bOpensCaseFile)
	{
		Controller->OpenCaseFile();
		return;
	}

	// A dialogue takes priority. The plain message is the fallback, so an
	// actor still responds if its dialogue file is missing or broken.
	if (!DialogueId.IsNone() && Controller->StartDialogue(DialogueId))
	{
		return;
	}
	if (!MessageBody.IsEmpty())
	{
		Controller->ShowMessage(MessageTitle, MessageBody);
	}
}

AUODoor::AUODoor()
{
}

void AUODoor::BeginPlay()
{
	Super::BeginPlay();
	ClosedLocation = GetActorLocation();
}

void AUODoor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bMoving)
	{
		return;
	}

	const FVector Target = bOpen ? ClosedLocation + SlideOffset : ClosedLocation;
	const FVector Next = FMath::VInterpConstantTo(GetActorLocation(), Target, DeltaSeconds, SlideSpeed);
	SetActorLocation(Next);

	if (Next.Equals(Target, 0.5))
	{
		SetActorLocation(Target);
		bMoving = false;
		SetActorTickEnabled(false);
	}
}

FText AUODoor::GetInteractionPrompt_Implementation() const
{
	return FText::FromString(bOpen ? TEXT("Close door") : TEXT("Open door"));
}

void AUODoor::Interact_Implementation(AActor* Interactor)
{
	bOpen = !bOpen;
	bMoving = true;
	SetActorTickEnabled(true);
}
