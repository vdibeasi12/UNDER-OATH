#include "World/UOPrecinctBuilder.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "Interaction/UOInteractableActor.h"
#include "Investigation/UOEvidenceActor.h"
#include "Investigation/UOSuspectCharacter.h"
#include "World/UOPlaceholderMaterial.h"
#include "UnderOath.h"

namespace
{
	const float BuilderWallHeight = 350.0f;
	const float BuilderWallThickness = 20.0f;

	const FLinearColor ColGround(0.16f, 0.18f, 0.16f);
	const FLinearColor ColAsphalt(0.035f, 0.035f, 0.04f);
	const FLinearColor ColSidewalk(0.42f, 0.42f, 0.42f);
	const FLinearColor ColFloor(0.3f, 0.31f, 0.34f);
	const FLinearColor ColOuterWall(0.45f, 0.4f, 0.34f);
	const FLinearColor ColInnerWall(0.62f, 0.63f, 0.66f);
	const FLinearColor ColFurniture(0.23f, 0.15f, 0.09f);
	const FLinearColor ColMetal(0.2f, 0.22f, 0.25f);
	const FLinearColor ColPolice(0.05f, 0.12f, 0.35f);
	const FLinearColor ColCivilian(0.4f, 0.4f, 0.42f);
	const FLinearColor ColAccent(0.83f, 0.66f, 0.26f);
	const FLinearColor ColWarehouse(0.3f, 0.2f, 0.16f);
	const FLinearColor ColHouse(0.55f, 0.5f, 0.42f);
	const FLinearColor ColRoof(0.25f, 0.1f, 0.08f);
	const FLinearColor ColEvidence(1.0f, 0.82f, 0.05f);

	struct FGreyboxBuilder
	{
		UWorld* World = nullptr;
		UStaticMesh* Cube = nullptr;
		int32 PointsOfInterest = 0;

		FActorSpawnParameters SpawnParams() const
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			return Params;
		}

		/** Solid box. Center and Size are in world centimetres. */
		void Box(const FVector& Center, const FVector& Size, const FLinearColor& Color) const
		{
			AStaticMeshActor* Actor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(Center), SpawnParams());
			if (!Actor)
			{
				return;
			}

			UStaticMeshComponent* Component = Actor->GetStaticMeshComponent();
			Component->SetMobility(EComponentMobility::Movable);
			Component->SetStaticMesh(Cube);
			Actor->SetActorScale3D(Size / 100.0);

			UOPlaceholderMaterial::Tint(Component, Color);
		}

		/** Axis-aligned wall from (X0,Y0) to (X1,Y1), standing on Z 0. */
		void Wall(float X0, float Y0, float X1, float Y1, const FLinearColor& Color, float Height = BuilderWallHeight) const
		{
			const FVector Center((X0 + X1) * 0.5f, (Y0 + Y1) * 0.5f, Height * 0.5f);
			const FVector Size(
				FMath::Abs(X1 - X0) + BuilderWallThickness,
				FMath::Abs(Y1 - Y0) + BuilderWallThickness,
				Height);
			Box(Center, Size, Color);
		}

		/** Prop sitting on the floor: Base is the centre of its footprint. */
		void Prop(const FVector& Base, const FVector& Size, const FLinearColor& Color) const
		{
			Box(Base + FVector(0.0, 0.0, Size.Z * 0.5), Size, Color);
		}

		AUOInteractableActor* PointOfInterest(
			const FVector& Base,
			EUOPlaceholderShape Shape,
			const FVector& Size,
			const FLinearColor& Color,
			const TCHAR* DiscoveryId,
			const TCHAR* Prompt,
			const TCHAR* Title,
			const TCHAR* Body,
			const TCHAR* DialogueId = nullptr)
		{
			AUOInteractableActor* Actor = World->SpawnActor<AUOInteractableActor>(AUOInteractableActor::StaticClass(), FTransform(Base), SpawnParams());
			if (!Actor)
			{
				return nullptr;
			}

			Actor->ConfigurePlaceholder(Shape, Size, Color);
			Actor->DiscoveryId = FName(DiscoveryId);
			Actor->Prompt = FText::FromString(Prompt);
			Actor->MessageTitle = FText::FromString(Title);
			Actor->MessageBody = FText::FromString(Body);
			if (DialogueId)
			{
				Actor->DialogueId = FName(DialogueId);
			}
			++PointsOfInterest;
			return Actor;
		}

		/** Collectable evidence. Bright yellow so it reads as an evidence marker in greybox. */
		void Evidence(const FVector& Base, const FVector& Size, const TCHAR* EvidenceId) const
		{
			AUOEvidenceActor* Actor = World->SpawnActor<AUOEvidenceActor>(AUOEvidenceActor::StaticClass(), FTransform(Base), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColEvidence);
				Actor->EvidenceId = FName(EvidenceId);
			}
		}

		/** Evidence that only exists while the given conditions pass. Optionally sets a discovery flag when collected. */
		void EvidenceWhen(const FVector& Base, const FVector& Size, const TCHAR* EvidenceId, const TArray<FUOStateCondition>& Conditions, const TCHAR* DiscoveryId = nullptr) const
		{
			AUOEvidenceActor* Actor = World->SpawnActor<AUOEvidenceActor>(AUOEvidenceActor::StaticClass(), FTransform(Base), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColEvidence);
				Actor->EvidenceId = FName(EvidenceId);
				if (DiscoveryId)
				{
					Actor->DiscoveryId = FName(DiscoveryId);
				}
				Actor->SetPresentWhen(Conditions);
			}
		}

		/** A character who is in the scene only while the conditions pass. Not counted as a point of interest. */
		void StoryCharacter(const FVector& Base, const FLinearColor& Color, const TCHAR* Prompt, const TCHAR* DialogueId, const TArray<FUOStateCondition>& Conditions, EUOPlaceholderShape Shape = EUOPlaceholderShape::Person, const FVector& Size = FVector::ZeroVector) const
		{
			AUOInteractableActor* Actor = World->SpawnActor<AUOInteractableActor>(AUOInteractableActor::StaticClass(), FTransform(Base), SpawnParams());
			if (Actor)
			{
				Actor->ConfigurePlaceholder(Shape, Size, Color);
				Actor->Prompt = FText::FromString(Prompt);
				Actor->DialogueId = FName(DialogueId);
				Actor->SetPresentWhen(Conditions);
			}
		}

		void Door(const FVector& Base, const FVector& Size, const FVector& SlideOffset) const
		{
			AUODoor* DoorActor = World->SpawnActor<AUODoor>(AUODoor::StaticClass(), FTransform(Base), SpawnParams());
			if (DoorActor)
			{
				DoorActor->ConfigurePlaceholder(EUOPlaceholderShape::Box, Size, ColMetal);
				DoorActor->SlideOffset = SlideOffset;
			}
		}

		void BuildLighting() const
		{
			if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(ADirectionalLight::StaticClass(), FTransform(FRotator(-48.0, 35.0, 0.0), FVector(0.0, 0.0, 3000.0)), SpawnParams()))
			{
				if (ULightComponent* Light = Sun->GetLightComponent())
				{
					Light->SetMobility(EComponentMobility::Movable);
				}
			}

			if (ASkyLight* Sky = World->SpawnActor<ASkyLight>(ASkyLight::StaticClass(), FTransform(FVector(0.0, 0.0, 3200.0)), SpawnParams()))
			{
				if (USkyLightComponent* SkyComponent = Sky->GetLightComponent())
				{
					SkyComponent->SetMobility(EComponentMobility::Movable);
					SkyComponent->bRealTimeCapture = true;
					SkyComponent->MarkRenderStateDirty();
				}
			}

			World->SpawnActor<ASkyAtmosphere>(ASkyAtmosphere::StaticClass(), FTransform::Identity, SpawnParams());
		}

		void BuildExterior()
		{
			// Ground, with its top face at Z 0.
			Box(FVector(0.0, 0.0, -25.0), FVector(16000.0, 16000.0, 50.0), ColGround);

			// Plaza in front of the precinct and the east-west street beyond it.
			Box(FVector(-400.0, 0.0, 1.0), FVector(800.0, 3400.0, 2.0), ColSidewalk);
			Box(FVector(-1100.0, 0.0, 1.0), FVector(600.0, 12000.0, 2.0), ColAsphalt);
			Box(FVector(-1500.0, 0.0, 1.0), FVector(200.0, 12000.0, 2.0), ColSidewalk);

			// Centre line dashes.
			for (int32 Index = -9; Index <= 9; ++Index)
			{
				Box(FVector(-1100.0, Index * 600.0, 2.5), FVector(12.0, 240.0, 1.0), ColAccent);
			}

			// Parked patrol car placeholder.
			Prop(FVector(-650.0, 700.0, 0.0), FVector(200.0, 460.0, 90.0), ColPolice);
			Box(FVector(-650.0, 720.0, 120.0), FVector(180.0, 240.0, 60.0), FLinearColor(0.85f, 0.85f, 0.88f));
			Box(FVector(-650.0, 720.0, 158.0), FVector(120.0, 30.0, 16.0), FLinearColor(0.8f, 0.05f, 0.05f));

			// Civilian car on the far kerb.
			Prop(FVector(-1300.0, -900.0, 0.0), FVector(200.0, 440.0, 85.0), ColCivilian);
			Box(FVector(-1300.0, -900.0, 112.0), FVector(180.0, 230.0, 55.0), FLinearColor(0.2f, 0.2f, 0.22f));

			// Warehouse shell south-west of the street. Loading door faces north.
			const float WX0 = -4200.0f;
			const float WX1 = -2000.0f;
			const float WY0 = -3600.0f;
			const float WY1 = -1600.0f;
			const float WH = 600.0f;
			Box(FVector((WX0 + WX1) * 0.5f, (WY0 + WY1) * 0.5f, 1.5f), FVector(WX1 - WX0, WY1 - WY0, 3.0f), ColFloor);
			Wall(WX0, WY0, WX0, WY1, ColWarehouse, WH);
			Wall(WX0, WY0, WX1, WY0, ColWarehouse, WH);
			Wall(WX0, WY1, WX1, WY1, ColWarehouse, WH);
			Wall(WX1, WY0, WX1, -2900.0f, ColWarehouse, WH);
			Wall(WX1, -2300.0f, WX1, WY1, ColWarehouse, WH);

			// Crates.
			Prop(FVector(-3600.0, -3200.0, 0.0), FVector(200.0, 200.0, 200.0), ColFurniture);
			Prop(FVector(-3600.0, -2950.0, 0.0), FVector(200.0, 200.0, 200.0), ColFurniture);
			Prop(FVector(-3380.0, -3200.0, 0.0), FVector(200.0, 200.0, 120.0), ColFurniture);
			Prop(FVector(-2600.0, -2000.0, 0.0), FVector(300.0, 200.0, 160.0), ColFurniture);
			Prop(FVector(-3900.0, -2000.0, 0.0), FVector(160.0, 500.0, 260.0), ColMetal);

			PointOfInterest(
				FVector(-3000.0, -2600.0, 0.0), EUOPlaceholderShape::Box, FVector(120.0, 120.0, 90.0), ColAccent,
				TEXT("warehouse_dock"),
				TEXT("Inspect shipping crate"),
				TEXT("HARBOR STREET WAREHOUSE"),
				TEXT("Shipping labels for a Moretti-linked freight company. Whatever was on these pallets left in a hurry."));

			// Harbor Street robbery scene. Ids match Content/Data/Cases/harbor_street_robbery.json.
			Evidence(FVector(-2600.0, -2000.0, 160.0), FVector(45.0, 32.0, 6.0), TEXT("ev_shipping_manifest"));
			Evidence(FVector(-2080.0, -2850.0, 0.0), FVector(22.0, 16.0, 10.0), TEXT("ev_cut_padlock"));
			Evidence(FVector(-3300.0, -2850.0, 0.0), FVector(14.0, 14.0, 14.0), TEXT("ev_shell_casing"));
			Evidence(FVector(-1800.0, -2600.0, 2.0), FVector(120.0, 220.0, 3.0), TEXT("ev_tire_tracks"));

			AUOInteractableActor* Guard = PointOfInterest(
				FVector(-1880.0, -2150.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColMetal,
				TEXT("warehouse_guard"),
				TEXT("Talk to the night guard"),
				TEXT("NIGHT GUARD"),
				TEXT("I already told the uniforms. I didn't see much."),
				TEXT("warehouse_guard"));
			if (Guard)
			{
				Guard->SetPresentWhen({ FUOStateCondition::Make(EUOConditionType::MissionNotComplete, TEXT("M02")) });
			}

			// Residential row east of the plaza, south of the street.
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const float HouseY = 1900.0f + Index * 1100.0f;
				Prop(FVector(-2600.0, HouseY, 0.0), FVector(900.0, 800.0, 320.0), ColHouse);
				Box(FVector(-2600.0, HouseY, 350.0), FVector(980.0, 880.0, 60.0), ColRoof);
				Prop(FVector(-2120.0, HouseY, 0.0), FVector(60.0, 120.0, 210.0), ColFurniture);
			}

			PointOfInterest(
				FVector(-1850.0, 1900.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColCivilian,
				TEXT("resident"),
				TEXT("Talk to resident"),
				TEXT("RESIDENT"),
				TEXT("You the new detective? Folks around here stopped calling the 14th a long time ago. Maybe you can change that."),
				TEXT("resident_intro"));

			// The box truck from the warehouse job, dumped behind the row houses.
			Prop(FVector(-3450.0, 2450.0, 0.0), FVector(620.0, 240.0, 60.0), ColAsphalt);
			Box(FVector(-3520.0, 2450.0, 190.0), FVector(440.0, 236.0, 260.0), FLinearColor(0.75f, 0.75f, 0.72f));
			Box(FVector(-3210.0, 2450.0, 140.0), FVector(140.0, 220.0, 160.0), FLinearColor(0.2f, 0.25f, 0.3f));

			// The driver. He appears once Reed has been briefed, and runs east behind the houses.
			if (AUOSuspectCharacter* Driver = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 90.0, 0.0), FVector(-3250.0, 2750.0, 100.0)),
				SpawnParams()))
			{
				Driver->DisplayName = FText::FromString(TEXT("the driver"));
				Driver->ActivateDiscovery = TEXT("m02_reported");
				Driver->CaughtDiscovery = TEXT("m02_suspect_caught");
				Driver->EscapedDiscovery = TEXT("m02_suspect_escaped");
				Driver->ResolvedDiscovery = TEXT("m02_suspect_resolved");
				Driver->CaughtDialogueId = TEXT("m02_driver");
				Driver->FleeWaypoints.Add(FVector(-3400.0, 3600.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-3400.0, 4950.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-1750.0, 5350.0, 0.0));
				Driver->FleeWaypoints.Add(FVector(-1150.0, 6600.0, 0.0));
			}
		}

		void BuildChapterOneLocations()
		{
			const auto Found = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::Discovery, Id); };
			const auto NotFound = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::NoDiscovery, Id); };
			const auto Done = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionComplete, Id); };
			const auto NotDone = [](const TCHAR* Id) { return FUOStateCondition::Make(EUOConditionType::MissionNotComplete, Id); };

			const FLinearColor ColBrick(0.35f, 0.16f, 0.12f);
			const FLinearColor ColDiner(0.55f, 0.12f, 0.12f);
			const FLinearColor ColOffice(0.5f, 0.52f, 0.48f);
			const FLinearColor ColSuit(0.08f, 0.08f, 0.1f);

			// ---- Mission 3: Carver Street apartment, west along the street past the warehouse.
			// Footprint X -3000..-1800, Y -6000..-4800. Door on the street side.
			Box(FVector(-2400.0, -5400.0, 1.5), FVector(1200.0, 1200.0, 3.0), ColFloor);
			Wall(-1800.0f, -6000.0f, -1800.0f, -5500.0f, ColBrick);
			Wall(-1800.0f, -5300.0f, -1800.0f, -4800.0f, ColBrick);
			Wall(-3000.0f, -6000.0f, -3000.0f, -4800.0f, ColBrick);
			Wall(-3000.0f, -6000.0f, -1800.0f, -6000.0f, ColBrick);
			Wall(-3000.0f, -4800.0f, -1800.0f, -4800.0f, ColBrick);
			Wall(-2400.0f, -6000.0f, -2400.0f, -5100.0f, ColInnerWall);
			Wall(-2400.0f, -4900.0f, -2400.0f, -4800.0f, ColInnerWall);
			Prop(FVector(-2100.0, -5750.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(-2850.0, -5850.0, 0.0), FVector(200.0, 90.0, 45.0), ColCivilian);

			const TArray<FUOStateCondition> DuringM03 = { Done(TEXT("M02")), Found(TEXT("m03_started")), NotDone(TEXT("M03")) };
			EvidenceWhen(FVector(-2100.0, -5750.0, 75.0), FVector(30.0, 22.0, 4.0), TEXT("ev_threat_note"), DuringM03);
			EvidenceWhen(FVector(-2850.0, -5850.0, 45.0), FVector(16.0, 10.0, 6.0), TEXT("ev_burner_phone"), DuringM03);

			// The witness hides in the back room until the player has spoken to him.
			StoryCharacter(FVector(-2750.0, -5200.0, 0.0), ColMetal, TEXT("Talk to Walt Kessler"), TEXT("m03_witness"),
				{ Done(TEXT("M02")), Found(TEXT("m03_started")), NotFound(TEXT("m03_ambush")) });

			// The man watching the building. He comes after the player once the ambush starts.
			if (AUOSuspectCharacter* Enforcer = World->SpawnActor<AUOSuspectCharacter>(
				AUOSuspectCharacter::StaticClass(),
				FTransform(FRotator(0.0, 90.0, 0.0), FVector(-2000.0, -6500.0, 100.0)),
				SpawnParams()))
			{
				Enforcer->bHuntsPlayer = true;
				Enforcer->DisplayName = FText::FromString(TEXT("A Moretti enforcer"));
				Enforcer->ActivateDiscovery = TEXT("m03_ambush");
				Enforcer->CaughtDiscovery = TEXT("m03_ambush_caught");
				Enforcer->ResolvedDiscovery = TEXT("m03_escape_done");
				Enforcer->NoticeDistance = 20000.0f;
				Enforcer->CatchDistance = 140.0f;
				Enforcer->FleeSpeed = 600.0f;
				Enforcer->AlertTitle = FText::FromString(TEXT("THEY WERE WATCHING THE BUILDING"));
				Enforcer->AlertBody = FText::FromString(TEXT("A Moretti enforcer is coming for you. Sprint for the precinct and get to the front desk."));
				Enforcer->HunterCaughtTitle = FText::FromString(TEXT("THEY CAUGHT UP WITH YOU"));
				Enforcer->HunterCaughtBody = FText::FromString(TEXT("He gets a few hard hits in before a patrol car scares him off. Anyone with you was not so lucky."));
			}

			// ---- Mission 4: Moretti Construction Supply, east of the precinct.
			// Office footprint X 1400..2200, Y 2400..3400. Door faces the street.
			Box(FVector(1200.0, 3400.0, 1.0), FVector(2000.0, 2000.0, 2.0), ColSidewalk);
			Box(FVector(1800.0, 2900.0, 2.5), FVector(800.0, 1000.0, 3.0), ColFloor);
			Wall(1400.0f, 2400.0f, 1400.0f, 2800.0f, ColOffice);
			Wall(1400.0f, 3000.0f, 1400.0f, 3400.0f, ColOffice);
			Wall(2200.0f, 2400.0f, 2200.0f, 3400.0f, ColOffice);
			Wall(1400.0f, 2400.0f, 2200.0f, 2400.0f, ColOffice);
			Wall(1400.0f, 3400.0f, 2200.0f, 3400.0f, ColOffice);
			Box(FVector(1380.0, 2900.0, 400.0), FVector(40.0, 700.0, 100.0), ColAccent);
			Prop(FVector(1800.0, 3150.0, 0.0), FVector(100.0, 200.0, 75.0), ColFurniture);
			Prop(FVector(2100.0, 2520.0, 0.0), FVector(90.0, 120.0, 60.0), ColMetal);
			Prop(FVector(600.0, 3900.0, 0.0), FVector(300.0, 300.0, 140.0), ColFurniture);
			Prop(FVector(950.0, 4050.0, 0.0), FVector(300.0, 300.0, 220.0), ColFurniture);
			Prop(FVector(500.0, 2700.0, 0.0), FVector(240.0, 120.0, 90.0), ColCivilian);

			const TArray<FUOStateCondition> DuringM04 = { Done(TEXT("M03")), Found(TEXT("m04_started")), NotDone(TEXT("M04")) };
			EvidenceWhen(FVector(1800.0, 3150.0, 75.0), FVector(34.0, 26.0, 5.0), TEXT("ev_delivery_log"), DuringM04, TEXT("m04_has_proof"));
			EvidenceWhen(FVector(2100.0, 2520.0, 60.0), FVector(40.0, 30.0, 20.0), TEXT("ev_permit_filings"), DuringM04);
			StoryCharacter(FVector(900.0, 3000.0, 0.0), ColSuit, TEXT("Talk to Anthony Moretti"), TEXT("m04_moretti"), DuringM04);
			StoryCharacter(FVector(1950.0, 2750.0, 0.0), ColCivilian, TEXT("Talk to Dana Whitlock"), TEXT("m04_bookkeeper"), DuringM04);

			// ---- Mission 5: Lucky's Diner, across the street from the precinct.
			// Footprint X -2600..-1800, Y -500..500. Door faces the street.
			Box(FVector(-2200.0, 0.0, 1.5), FVector(800.0, 1000.0, 3.0), ColFloor);
			Wall(-1800.0f, -500.0f, -1800.0f, -100.0f, ColDiner);
			Wall(-1800.0f, 100.0f, -1800.0f, 500.0f, ColDiner);
			Wall(-2600.0f, -500.0f, -2600.0f, 500.0f, ColDiner);
			Wall(-2600.0f, -500.0f, -1800.0f, -500.0f, ColDiner);
			Wall(-2600.0f, 500.0f, -1800.0f, 500.0f, ColDiner);
			Prop(FVector(-2450.0, -150.0, 0.0), FVector(90.0, 500.0, 105.0), ColMetal);
			Prop(FVector(-2150.0, 330.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);

			StoryCharacter(FVector(-2300.0, 330.0, 0.0), ColWarehouse, TEXT("Talk to Eddie Russo"), TEXT("m05_eddie"),
				{ Done(TEXT("M04")), Found(TEXT("m05_started")), NotFound(TEXT("m05_decided")) });

			// The call that ends the chapter comes in on a bullpen desk phone.
			StoryCharacter(FVector(1700.0, -200.0, 75.0), ColAccent, TEXT("Answer the phone"), TEXT("m05_unknown_caller"),
				{ Found(TEXT("m05_decided")), NotFound(TEXT("m05_call")) },
				EUOPlaceholderShape::Box, FVector(22.0, 22.0, 12.0));
		}

		void BuildPrecinct()
		{
			// Floor slab.
			Box(FVector(1500.0, 0.0, 2.0), FVector(3000.0, 3000.0, 4.0), ColFloor);

			// Outer walls. The south wall has a 300 cm entrance at Y 0.
			Wall(0.0f, -1500.0f, 0.0f, -150.0f, ColOuterWall);
			Wall(0.0f, 150.0f, 0.0f, 1500.0f, ColOuterWall);
			Wall(3000.0f, -1500.0f, 3000.0f, 1500.0f, ColOuterWall);
			Wall(0.0f, -1500.0f, 3000.0f, -1500.0f, ColOuterWall);
			Wall(0.0f, 1500.0f, 3000.0f, 1500.0f, ColOuterWall);

			// Sign block over the entrance.
			Box(FVector(-20.0, 0.0, 400.0), FVector(40.0, 700.0, 100.0), ColPolice);

			// Reception | back offices.
			Wall(1000.0f, -1500.0f, 1000.0f, -150.0f, ColInnerWall);
			Wall(1000.0f, 150.0f, 1000.0f, 1500.0f, ColInnerWall);

			// West strip (captain's office, briefing room) | bullpen.
			Wall(1000.0f, -500.0f, 1400.0f, -500.0f, ColInnerWall);
			Wall(1600.0f, -500.0f, 2400.0f, -500.0f, ColInnerWall);
			Wall(2600.0f, -500.0f, 3000.0f, -500.0f, ColInnerWall);
			Wall(2000.0f, -1500.0f, 2000.0f, -500.0f, ColInnerWall);

			// Bullpen | east strip (evidence room, interrogation).
			Wall(1000.0f, 500.0f, 1400.0f, 500.0f, ColInnerWall);
			Wall(1600.0f, 500.0f, 2400.0f, 500.0f, ColInnerWall);
			Wall(2600.0f, 500.0f, 3000.0f, 500.0f, ColInnerWall);
			Wall(2000.0f, 500.0f, 2000.0f, 1500.0f, ColInnerWall);

			// Sliding doors: captain's office and evidence room.
			Door(FVector(1500.0, -500.0, 0.0), FVector(200.0, 14.0, 300.0), FVector(-195.0, 0.0, 0.0));
			Door(FVector(1500.0, 500.0, 0.0), FVector(200.0, 14.0, 300.0), FVector(-195.0, 0.0, 0.0));

			// Reception.
			Prop(FVector(600.0, -650.0, 0.0), FVector(120.0, 520.0, 110.0), ColFurniture);
			Prop(FVector(250.0, 900.0, 0.0), FVector(120.0, 500.0, 45.0), ColMetal);
			PointOfInterest(
				FVector(720.0, -650.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColPolice,
				TEXT("desk_sergeant"),
				TEXT("Talk to the desk sergeant"),
				TEXT("DESK SERGEANT"),
				TEXT("Task force is through the doors behind me. Captain Reed's office is first on the left. Try not to get lost on day one."),
				TEXT("desk_sergeant_intro"));

			// Bullpen.
			Prop(FVector(1700.0, -200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(1700.0, 200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(2400.0, -200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			Prop(FVector(2400.0, 200.0, 0.0), FVector(160.0, 90.0, 75.0), ColFurniture);
			PointOfInterest(
				FVector(1850.0, 200.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColCivilian,
				TEXT("mitchell"),
				TEXT("Talk to Detective Mitchell"),
				TEXT("DETECTIVE SARAH MITCHELL"),
				TEXT("So you are my new partner. I read your file. Here is how this works: I notice things, you notice things, and we tell each other. All of it."),
				TEXT("mitchell_intro"));
			AUOInteractableActor* Terminal = PointOfInterest(
				FVector(2400.0, -200.0, 75.0), EUOPlaceholderShape::Box, FVector(12.0, 55.0, 40.0), FLinearColor(0.05f, 0.25f, 0.3f),
				TEXT("case_terminal"),
				TEXT("Use case terminal"),
				TEXT("CASE MANAGEMENT TERMINAL"),
				TEXT("The terminal is not responding."));
			if (Terminal)
			{
				Terminal->bOpensCaseFile = true;
			}

			// Captain's office.
			Prop(FVector(1600.0, -1100.0, 0.0), FVector(100.0, 220.0, 78.0), ColFurniture);
			PointOfInterest(
				FVector(1730.0, -1100.0, 0.0), EUOPlaceholderShape::Person, FVector::ZeroVector, ColPolice,
				TEXT("captain_reed"),
				TEXT("Talk to Captain Reed"),
				TEXT("CAPTAIN MARCUS REED"),
				TEXT("Welcome to Blackridge. Around here the job is different. Witnesses change their stories. Evidence goes missing. Keep your eyes open, Detective."),
				TEXT("captain_reed_intro"));

			// Briefing room.
			Prop(FVector(2500.0, -1000.0, 0.0), FVector(260.0, 500.0, 74.0), ColFurniture);
			PointOfInterest(
				FVector(2975.0, -1000.0, 90.0), EUOPlaceholderShape::Box, FVector(14.0, 520.0, 180.0), FLinearColor(0.85f, 0.85f, 0.8f),
				TEXT("briefing_board"),
				TEXT("Attend the briefing"),
				TEXT("MORNING BRIEFING"),
				TEXT("Organized Crime Task Force. Open item: overnight robbery at a Harbor Street warehouse."),
				TEXT("morning_briefing"));

			// Evidence room.
			Prop(FVector(1250.0, 1350.0, 0.0), FVector(400.0, 60.0, 240.0), ColMetal);
			Prop(FVector(1750.0, 1350.0, 0.0), FVector(400.0, 60.0, 240.0), ColMetal);
			PointOfInterest(
				FVector(1500.0, 1000.0, 0.0), EUOPlaceholderShape::Box, FVector(90.0, 140.0, 100.0), ColAccent,
				TEXT("evidence_locker"),
				TEXT("Inspect evidence locker"),
				TEXT("EVIDENCE ROOM"),
				TEXT("Sealed bags, a sign-out sheet, and three gaps where items should be. Evidence handling arrives in Phase 2."));

			// Interrogation.
			Prop(FVector(2500.0, 1000.0, 0.0), FVector(120.0, 180.0, 74.0), ColMetal);
			PointOfInterest(
				FVector(2985.0, 1000.0, 110.0), EUOPlaceholderShape::Box, FVector(10.0, 360.0, 140.0), FLinearColor(0.1f, 0.12f, 0.16f),
				TEXT("interrogation_mirror"),
				TEXT("Look through the one-way glass"),
				TEXT("INTERROGATION ROOM"),
				TEXT("An empty chair and a bolted table. Suspect interviews arrive with the dialogue system in Phase 2."));
		}
	};
}

FUOBuildResult FUOPrecinctBuilder::Build(UWorld* World)
{
	FUOBuildResult Result;
	if (!World)
	{
		return Result;
	}

	FGreyboxBuilder Builder;
	Builder.World = World;
	Builder.Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!Builder.Cube)
	{
		UE_LOG(LogUnderOath, Error, TEXT("Could not load /Engine/BasicShapes/Cube. The greybox world was not built."));
		return Result;
	}

	Builder.BuildLighting();
	Builder.BuildExterior();
	Builder.BuildPrecinct();
	Builder.BuildChapterOneLocations();

	// Player starts on the plaza facing the entrance (+X).
	Result.PlayerStart = World->SpawnActor<APlayerStart>(
		APlayerStart::StaticClass(),
		FTransform(FRotator::ZeroRotator, FVector(-500.0, 0.0, 110.0)),
		Builder.SpawnParams());
	Result.PointsOfInterest = Builder.PointsOfInterest;
	return Result;
}
