#include "Core/UOGameMode.h"
#include "Player/UOPlayerCharacter.h"
#include "Player/UOPlayerController.h"
#include "UI/UOHUD.h"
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
