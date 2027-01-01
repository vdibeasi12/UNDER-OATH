#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/UOInteractable.h"
#include "UOEnemyCharacter.generated.h"

class UStaticMeshComponent;

UENUM()
enum class EUOEnemyState : uint8
{
	/** Not in the scene yet. */
	Dormant,
	/** Standing guard; has not seen the detective. */
	Guarding,
	/** Fighting. */
	Fighting,
	/** Hands up. Can be arrested. */
	Surrendered,
	/** Shot or arrested. Removed from the scene. */
	Gone
};

/**
 * An armed hostile.
 *
 * Guards a spot until it sees the detective, then closes to shooting range
 * and fires. A badly hurt enemy, or the last one of a group, may give up; a
 * surrendered enemy can be arrested, and shooting one is recorded against
 * the detective. Like suspects, everything that matters is written to the
 * persistent state as discovery flags, so missions and dialogue can react.
 *
 * There is no pathfinding yet: enemies run straight at the detective and
 * walls stop them. There is no cover use and no melee.
 */
UCLASS()
class UNDEROATH_API AUOEnemyCharacter : public ACharacter, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOEnemyCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** Hit by the detective's weapon. */
	void TakeShot(float Damage);

	/** Hit by the detective's taser: down and ready to be cuffed, without a wound. */
	void TakeTaser();

	/** Puts the enemy back at its post and re-reads the persistent state. Call after a new game, a load, or the detective going down. */
	void ResetFromState();

	/** For enemies reused by dispatch calls: put this one at a spot, armed and on guard. */
	void Deploy(const FVector& Location, FName InGroup, const FText& InName);

	/** Takes the enemy out of the scene without it counting as shot or arrested. */
	void Retire();

	/** True once this enemy has been shot or arrested, as opposed to reset or retired. */
	bool WasDefeated() const { return bDefeated; }

	/** A pooled enemy is not part of the story. It stays out of the scene until something deploys it. */
	bool bPooled = false;

	/** False for someone who is breaking the law but will not shoot it out: they carry on until the detective walks up, then give up. */
	bool bFights = true;

	/** How close the detective has to come before someone who does not fight gives up. */
	float GiveUpRange = 650.0f;

	EUOEnemyState GetEnemyState() const { return EnemyState; }
	bool IsOutOfTheFight() const { return EnemyState == EUOEnemyState::Gone || EnemyState == EUOEnemyState::Surrendered; }

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	FText DisplayName;

	/** Enemies with the same group fight together and are counted together. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	FName GroupId;

	/** The enemy appears once this discovery flag is set. None = present from the start. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	FName ActivateDiscovery;

	/** Set when every enemy in the group has been shot or arrested. The whole group stays gone once it is set. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	FName ClearedDiscovery;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	float MaxHealth = 70.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	float SightRange = 2400.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	float PreferredRange = 900.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	float ShotDamage = 11.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	float MoveSpeed = 330.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Enemy")
	FLinearColor BodyColor = FLinearColor(0.35f, 0.08f, 0.08f);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	/** The placeholder person: legs, torso, arms, head. Drawn in place of the old cylinder. */
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<class UUOHumanFigureComponent> Figure;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

private:
	void EnterState(EUOEnemyState NewState);
	void SetPresentInWorld(bool bPresent);
	bool HasFlag(FName Flag) const;
	void SetFlag(FName Flag) const;
	bool CanSee(const AActor* Target) const;
	void AlertGroup();
	void CheckGroupCleared();
	int32 CountGroupStillFighting() const;

	EUOEnemyState EnemyState = EUOEnemyState::Dormant;
	FVector StartLocation = FVector::ZeroVector;
	FRotator StartRotation = FRotator::ZeroRotator;
	float Health = 70.0f;
	float ShotTimer = 1.0f;
	float StrafePhase = 0.0f;
	bool bStartCaptured = false;
	bool bDefeated = false;
};
