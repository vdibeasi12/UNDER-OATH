#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UOCombatComponent.generated.h"

/** Numbers shared by everyone who shoots, kept in one place so they can be tested. */
struct UNDEROATH_API FUOCombatMath
{
	/**
	 * Chance that one enemy shot hits the player.
	 * Falls with distance; crouching and moving fast both make the player harder to hit.
	 */
	static float EnemyHitChance(float DistanceCm, bool bTargetCrouched, bool bTargetMovingFast);
};

/**
 * The detective's sidearm and health.
 *
 * First-pass combat: a pistol that must be drawn and aimed before it fires,
 * hit-scan shots from the camera, a magazine and a reserve, and health that
 * comes back after a few seconds without being hit. No cover system, no
 * melee, no other weapons yet.
 */
UCLASS(ClassGroup = (UnderOath), meta = (BlueprintSpawnableComponent))
class UNDEROATH_API UUOCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UUOCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetWeaponDrawn(bool bDrawn);
	void SetAiming(bool bWantsAim);
	void StartReload();

	/** Fires one shot if the weapon is drawn, aimed, loaded and ready. Returns true if a shot left the barrel. */
	bool TryFire();

	/** Applies damage from an enemy. Returns true if this put the detective down. */
	bool ApplyDamage(float Amount);

	/** Full health, full magazine, weapon holstered. */
	void ResetForNewLife();

	bool IsWeaponDrawn() const { return bWeaponDrawn; }
	bool IsAiming() const { return bWeaponDrawn && bAiming; }
	bool IsReloading() const { return ReloadRemaining > 0.0f; }
	float GetHealth() const { return Health; }
	int32 GetAmmoInMagazine() const { return AmmoInMagazine; }
	int32 GetAmmoInReserve() const { return AmmoInReserve; }

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float MaxHealth = 100.0f;

	/** Seconds without being hit before health starts to return. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float RegenDelay = 5.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float RegenPerSecond = 14.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	int32 MagazineSize = 12;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	int32 StartingReserve = 48;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float ShotDamage = 34.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float ShotInterval = 0.28f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float ReloadSeconds = 1.6f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float Range = 9000.0f;

private:
	float Health = 100.0f;
	int32 AmmoInMagazine = 12;
	int32 AmmoInReserve = 48;
	float SinceLastHit = 100.0f;
	float ShotCooldown = 0.0f;
	float ReloadRemaining = 0.0f;
	bool bWeaponDrawn = false;
	bool bAiming = false;
};
