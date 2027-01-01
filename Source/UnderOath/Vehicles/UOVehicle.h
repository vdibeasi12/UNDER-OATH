#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "Interaction/UOInteractable.h"
#include "UOVehicle.generated.h"

class UBoxComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/** Lights and siren rules, kept apart from the car so they can be tested. */
struct UNDEROATH_API FUOSirenMath
{
	/** The two roof lights take turns. True while it is the red one's turn. */
	static bool IsRedLit(double Seconds);

	/** Traffic this close to a car running its siren pulls over and stops. Centimetres. */
	static bool TrafficYields(float DistanceToSiren);

	/** How far towards the kerb a yielding car moves. Centimetres. */
	static float PullOverDistance() { return 190.0f; }
};

/**
 * A car the detective can get into and drive.
 *
 * This is an arcade model, not a physics simulation: the car keeps a forward
 * speed, turns at a rate that depends on that speed, and is moved with a
 * collision sweep so walls and other cars stop it. The world is flat, so the
 * car stays at a fixed height. It is built from basic shapes and needs no
 * assets. A physics vehicle with suspension can replace it later without
 * changing how the player gets in and out.
 */
UCLASS()
class UNDEROATH_API AUOVehicle : public APawn, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOVehicle();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	void SetBodyColor(const FLinearColor& Color);

	/** Zeroes held input. Call when input is taken away (menu, conversation). */
	void ClearInput();

	/** Stops the car where it is. */
	void StopDead();

	/** Speed for the HUD, in miles per hour. Never negative. */
	int32 GetSpeedMph() const;

	/** True for the detective's own car, which has a radio, lights and a siren. */
	bool IsPoliceCar() const;

	bool IsSirenOn() const { return bSirenOn; }

	/** Centimetres per second along the car's nose. Negative when reversing. */
	float GetForwardSpeed() const { return Speed; }

	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	FText DisplayName;

	/** Centimetres per second. 2800 is about 63 mph. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float MaxSpeed = 2800.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float MaxReverseSpeed = 900.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float Acceleration = 1100.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float BrakeDeceleration = 2800.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float CoastDeceleration = 450.0f;

	/** Degrees per second at full lock, once the car is moving properly. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Vehicle")
	float TurnRate = 85.0f;

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Vehicle")
	TObjectPtr<UBoxComponent> Collision;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BodyMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> CabinMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> NoseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> RedLight;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UStaticMeshComponent> BlueLight;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

private:
	void BuildInputAssets();

	void HandleDrive(const FInputActionValue& Value);
	void HandleAccelerate(const FInputActionValue& Value);
	void HandleReverse(const FInputActionValue& Value);
	void HandleHandbrakeOn();
	void HandleHandbrakeOff();
	void HandleSirenPressed();
	void HandleSirenReleased();
	void HandleExitPressed();
	void HandleExitReleased();
	void HandlePausePressed();
	void HandlePauseReleased();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> DriveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AccelerateAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ReverseAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> HandbrakeAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SirenAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ExitAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PauseAction;

	TWeakObjectPtr<APlayerController> Driver;

	FVector2D DriveInput = FVector2D::ZeroVector;
	float AccelerateInput = 0.0f;
	float ReverseInput = 0.0f;
	bool bHandbrake = false;
	bool bExitDown = false;
	bool bSirenDown = false;
	bool bSirenOn = false;
	bool bPauseDown = false;

	/** Forward speed in centimetres per second. Negative when reversing. */
	float Speed = 0.0f;
	float RideHeight = 0.0f;
	double EnteredAt = 0.0;
	FLinearColor BodyColor = FLinearColor(0.08f, 0.1f, 0.16f);
};
