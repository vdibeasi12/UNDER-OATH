#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "UOHumanFigureComponent.generated.h"

class UStaticMeshComponent;

UENUM()
enum class EUOFigurePose : uint8
{
	/** Arms at the sides. They swing when the owner walks. */
	Standing,
	/** Right arm out in front, holding a weapon. */
	Aiming,
	/** Both hands in the air. */
	HandsUp
};

/** The geometry of a placeholder person, kept apart from the component so it can be tested. Centimetres, feet at zero. */
struct UNDEROATH_API FUOFigureMath
{
	static float HipHeight() { return 88.0f; }
	static float ShoulderHeight() { return 148.0f; }
	static float LegLength() { return 88.0f; }
	static float ArmLength() { return 62.0f; }
	static float TotalHeight() { return 180.0f; }

	/**
	 * Centre of a limb that hangs from Pivot and has been swung by PitchDegrees.
	 * Zero hangs straight down, 90 points forward (+X), 180 points straight up.
	 */
	static FVector LimbCentre(const FVector& Pivot, float Length, float PitchDegrees);

	/** How far a limb swings at this point in a stride. Nothing when standing still. */
	static float SwingDegrees(float Phase, float Speed);
};

/**
 * A person built from a few boxes and a sphere: legs, a torso, arms, a head
 * and hair. It stands in for a character model until the game has art. The
 * legs and arms swing when the owner walks, it can raise its hands or hold a
 * weapon out, and it ducks when a character crouches.
 *
 * Put the component where the feet are. Jacket and trouser colours can be set
 * at any time, before or after play begins.
 */
UCLASS(ClassGroup = (UnderOath), meta = (BlueprintSpawnableComponent))
class UNDEROATH_API UUOHumanFigureComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UUOHumanFigureComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetJacketColor(const FLinearColor& Color);
	void SetTrouserColor(const FLinearColor& Color);
	void SetPose(EUOFigurePose NewPose);
	void SetFigureVisible(bool bVisible);

	EUOFigurePose GetPose() const { return Pose; }

private:
	void BuildParts();
	void ApplyColors();
	void ApplyLimbs(float SwingNow);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Torso;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Hair;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeftLeg;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RightLeg;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LeftArm;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> RightArm;

	FLinearColor JacketColor = FLinearColor(0.25f, 0.27f, 0.32f);
	FLinearColor TrouserColor = FLinearColor(0.07f, 0.07f, 0.09f);
	EUOFigurePose Pose = EUOFigurePose::Standing;
	float StridePhase = 0.0f;
	float LastSwing = 0.0f;
	bool bBuilt = false;
	bool bFigureVisible = true;
	bool bWasCrouched = false;
};
