#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "UOBackup.generated.h"

class AUOPlayerController;
class UUOHumanFigureComponent;

/** The rules for calling in help, kept apart from the actors so they can be tested. */
struct UNDEROATH_API FUOBackupRules
{
	/** Patrol backup comes for anything, but not again straight away. */
	static bool MayRequestBackup(float SecondsSinceLast);

	/** SWAT only rolls for something that warrants it: at least two armed people close by. */
	static bool MayRequestSwat(int32 ArmedNearby, float SecondsSinceLast);

	/** How good a shot an officer is, on the same 0-100 scale the partner's loyalty uses. */
	static int32 Skill(bool bSwat) { return bSwat ? 95 : 55; }

	static int32 BackupOfficers() { return 2; }
	static int32 SwatOfficers() { return 4; }
	static float BackupDelay() { return 14.0f; }
	static float SwatDelay() { return 26.0f; }
	static float Cooldown() { return 120.0f; }
};

/**
 * A uniformed officer, or a SWAT officer, who has been sent to help.
 *
 * They run to the detective, shoot back at anyone shooting, walk up to
 * anyone who has given up and arrest them, and leave when it has been quiet
 * for a while. Like the partner they cannot be hurt and do not find their
 * way round buildings: they walk straight, and are moved when stuck.
 */
UCLASS()
class UNDEROATH_API AUOBackupOfficer : public ACharacter
{
	GENERATED_BODY()

public:
	AUOBackupOfficer();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Puts the officer on the street at a spot, with a place to stand relative to the detective. */
	void SendIn(const FVector& Arrive, const FVector& PostOffset, bool bInSwat);

	/** Takes the officer off the street. */
	void StandDown();

	bool IsOnScene() const { return bOnScene; }

	/** True while there is someone to shoot at or arrest. */
	bool IsBusy() const { return bBusy; }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UUOHumanFigureComponent> Figure;

private:
	void ApplyOnScene();

	bool bOnScene = false;
	bool bSwat = false;
	bool bBusy = false;
	FVector Post = FVector::ZeroVector;
	float ShotCooldown = 0.0f;
	float StuckFor = 0.0f;
	FVector LastLocation = FVector::ZeroVector;
	FRandomStream Random;
};

/**
 * Answers requests for help. A request is a flag set from a conversation
 * (the phone, or the police computer): "backup_request" or "swat_request".
 * Units take a little while to arrive, then stay until things have been
 * quiet for a while.
 */
UCLASS()
class UNDEROATH_API AUOBackupManager : public AActor
{
	GENERATED_BODY()

public:
	AUOBackupManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	int32 CountArmedNear(const FVector& Where, float Range) const;
	void Arrive(AUOPlayerController* PlayerController, const APawn* PlayerPawn);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AUOBackupOfficer>> Officers;

	float SinceLastRequest = 1000.0f;
	float ArrivingIn = -1.0f;
	float QuietFor = 0.0f;
	bool bArrivingSwat = false;
	bool bOnScene = false;
};
