#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "UOPlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
class UUOCombatComponent;
class UUOInteractionComponent;
struct FInputActionValue;

/**
 * Third-person detective pawn. Movement, over-the-shoulder camera and input.
 * The body is a primitive placeholder until a skeletal character exists.
 *
 * Input actions and the mapping context are created in code so the project
 * runs without any .uasset files. Phase 2 can replace them with assets.
 */
UCLASS()
class UNDEROATH_API AUOPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AUOPlayerCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	UUOInteractionComponent* GetInteractionComponent() const { return Interaction; }
	UUOCombatComponent* GetCombat() const { return Combat; }
	bool IsSprinting() const { return bSprinting; }

	/** Jacket colour and build, from the character page. */
	void ApplyProfile(const struct FUOCharacterProfile& Profile);

	/** Holsters the weapon and puts the camera and movement back to normal. */
	void HolsterWeapon();

	/**
	 * Clears held-key state. Call whenever input is taken away from the pawn
	 * (menu, dialogue), because the key-release events never arrive.
	 */
	void ResetInputState();

	/**
	 * Ignores Interact for a moment. Used when a conversation closes, so the
	 * key press that closed it cannot immediately start it again.
	 */
	void BlockInteractBriefly(float Seconds = 0.75f);

	UPROPERTY(EditAnywhere, Category = "Under Oath|Movement")
	float WalkSpeed = 170.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Movement")
	float RunSpeed = 420.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Movement")
	float SprintSpeed = 680.0f;

	/** Degrees per second at full stick deflection, before the player's sensitivity setting. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Camera")
	float StickTurnRate = 60.0f;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Interaction")
	TObjectPtr<UUOInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	/** The placeholder person: legs, torso, arms, head. Drawn in place of the old cylinder. */
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<class UUOHumanFigureComponent> Figure;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> FacingMarker;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Combat")
	TObjectPtr<UUOCombatComponent> Combat;

	/** A dark bar in the gun hand, shown while the weapon is drawn. */
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> WeaponMesh;

private:
	void BuildInputAssets();
	void UpdateMoveSpeed();

	void HandleMove(const FInputActionValue& Value);
	void HandleLook(const FInputActionValue& Value);
	void HandleLookStick(const FInputActionValue& Value);
	void HandleJumpStarted();
	void HandleJumpCompleted();
	void HandleSprintStarted();
	void HandleSprintCompleted();
	void HandleWalkStarted();
	void HandleWalkCompleted();
	void HandleCrouchPressed();
	void HandleCrouchReleased();
	void HandleInteractPressed();
	void HandleInteractReleased();
	void HandlePausePressed();
	void HandlePauseReleased();
	void HandleWeaponPressed();
	void HandleWeaponReleased();
	void HandleAimStarted();
	void HandleAimCompleted();
	void HandleFirePressed();
	void HandleFireReleased();
	void HandleReloadPressed();
	void HandleSwitchWeaponPressed();
	void ApplyAimPose();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookStickAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WalkAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> WeaponAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AimAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> FireAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SwitchWeaponAction;

	bool bSprinting = false;
	bool bWalking = false;

	// Press actions are bound to both Started and Triggered and de-duplicated
	// with these flags, so one key press runs the action exactly once however
	// the engine reports it.
	bool bJumpDown = false;
	bool bCrouchDown = false;
	bool bInteractDown = false;
	bool bPauseDown = false;
	bool bWeaponDown = false;
	bool bFireDown = false;

	double InteractBlockedUntil = 0.0;
};
