#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/UOInteractable.h"
#include "UOPartnerCharacter.generated.h"

class AUOEnemyCharacter;
class AUOPlayerController;
class UUOHumanFigureComponent;

/** The partner's rules, kept apart from the character so they can be tested. */
struct UNDEROATH_API FUOPartnerMath
{
	/** Chance that one of the partner's shots lands. Better up close, and better from a partner who trusts the detective. */
	static float HitChance(float DistanceCm, int32 PartnerLoyalty);

	/** How fast the partner moves to keep up: nothing when close, a walk, then a run. Centimetres per second. */
	static float FollowSpeed(float DistanceCm);

	/** Beyond this the partner stops trying to walk and simply catches up. Centimetres. */
	static float CatchUpRange() { return 3200.0f; }
};

/**
 * Detective Sarah Mitchell, riding along.
 *
 * She is only out with the detective when asked to be (the phone, or by
 * talking to her), and never once the story has taken her away. She follows
 * on foot, rides in the car, shoots back at anyone shooting, and says what
 * she thinks. She cannot be hurt yet, and she finds her way by walking
 * straight at the detective and catching up when that fails: there is no
 * pathfinding in the game.
 */
UCLASS()
class UNDEROATH_API AUOPartnerCharacter : public ACharacter, public IUOInteractable
{
	GENERATED_BODY()

public:
	AUOPartnerCharacter();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

	/** The flag that says she is riding along. Set and cleared from conversations. */
	static FName AlongFlag() { return FName(TEXT("partner_along")); }

protected:
	UPROPERTY(VisibleAnywhere, Category = "Under Oath|Placeholder")
	TObjectPtr<UUOHumanFigureComponent> Figure;

private:
	void SetOut(bool bOut);
	void ApplyOut();
	void PlaceBeside(const APawn* PlayerPawn);
	void Follow(const APawn* PlayerPawn, float DeltaSeconds);
	void Fight(AUOPlayerController* PlayerController, const APawn* PlayerPawn, float DeltaSeconds);
	void Remark(AUOPlayerController* PlayerController, const TCHAR* Line);
	bool IsStoryMitchellNear() const;

	bool bIsOut = false;
	bool bFighting = false;
	float ShotCooldown = 0.0f;
	float RemarkCooldown = 0.0f;
	float StoryCheckCooldown = 0.0f;
	float StuckFor = 0.0f;
	bool bStoryMitchellNear = false;
	bool bSawSurrender = false;
	bool bKnewShotSurrendered = false;
	FName LastDistrict;
	TSet<FName> DistrictsRemarked;
	FVector LastLocation = FVector::ZeroVector;
	FRandomStream Random;
};
