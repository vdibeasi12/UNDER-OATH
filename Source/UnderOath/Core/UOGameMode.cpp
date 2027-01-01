#include "Core/UOGameMode.h"
#include "Player/UOPlayerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UI/UOHUD.h"
#include "World/UOAmbientLife.h"
#include "World/UOCityBuilder.h"
#include "Partner/UOBackup.h"
#include "Partner/UOPartnerCharacter.h"
#include "World/UODispatch.h"
#include "World/UOStreetCrime.h"
#include "World/UOPrecinctBuilder.h"
#include "UnderOath.h"

AUOGameMode::AUOGameMode()
{
	DefaultPawnClass = AUOPlayerCharacter::StaticClass();
	PlayerControllerClass = AUOPlayerController::StaticClass();
	HUDClass = AUOHUD::StaticClass();
}

void AUOGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	if (bBuildGreyboxWorld && GetWorld())
	{
		const FUOBuildResult Result = FUOPrecinctBuilder::Build(GetWorld());
		SpawnedPlayerStart = Result.PlayerStart;
		PointOfInterestCount = Result.PointsOfInterest;
		UE_LOG(LogUnderOath, Log, TEXT("Greybox world built: %d points of interest."), PointOfInterestCount);

		// The wider city around the story core, then the people and traffic that use its roads.
		const FUOCityResult City = FUOCityBuilder::Build(GetWorld());
		if (City.Segments.Num() > 0)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			if (AUOAmbientLife* Life = GetWorld()->SpawnActor<AUOAmbientLife>(AUOAmbientLife::StaticClass(), FTransform::Identity, Params))
			{
				Life->Setup(City.Segments);
			}
			if (AUODispatch* Dispatch = GetWorld()->SpawnActor<AUODispatch>(AUODispatch::StaticClass(), FTransform::Identity, Params))
			{
				Dispatch->Setup(City.Segments);
			}
			if (AUOStreetCrime* StreetCrime = GetWorld()->SpawnActor<AUOStreetCrime>(AUOStreetCrime::StaticClass(), FTransform::Identity, Params))
			{
				StreetCrime->Setup(City.Segments);
			}
			// The partner waits out of sight until she is asked to ride along.
			GetWorld()->SpawnActor<AUOPartnerCharacter>(AUOPartnerCharacter::StaticClass(), FTransform(FVector(2400.0, 0.0, -6000.0)), Params);
			// And the desk that answers requests for backup and SWAT.
			GetWorld()->SpawnActor<AUOBackupManager>(AUOBackupManager::StaticClass(), FTransform::Identity, Params);
		}
	}
}

AActor* AUOGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (SpawnedPlayerStart)
	{
		return SpawnedPlayerStart;
	}
	return Super::ChoosePlayerStart_Implementation(Player);
}

FTransform AUOGameMode::GetPlayerStartTransform() const
{
	if (SpawnedPlayerStart)
	{
		return SpawnedPlayerStart->GetActorTransform();
	}
	return FTransform(FRotator::ZeroRotator, FVector(0.0, 0.0, 120.0));
}
