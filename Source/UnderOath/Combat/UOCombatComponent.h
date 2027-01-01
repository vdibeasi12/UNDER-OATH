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

/** What the detective can carry and use. */
UENUM()
enum class EUOWeapon : uint8
{
	Pistol,
	Shotgun,
	Taser,
	Count UMETA(Hidden)
};

/** The numbers for one weapon. */
struct UNDEROATH_API FUOWeaponSpec
{
	const TCHAR* Name = TEXT("");
	int32 MagazineSize = 1;
	int32 StartingReserve = 0;
	/** Damage from each pellet or round that lands. */
	float Damage = 0.0f;
	/** Traces per pull of the trigger. */
	int32 Pellets = 1;
	/** Half-angle of the cone the pellets spread over, in degrees. */
	float SpreadDegrees = 0.0f;
	float ShotInterval = 0.3f;
	float ReloadSeconds = 1.5f;
	/** Centimetres. */
	float Range = 9000.0f;
	/** Puts the target down without injury instead of wounding. */
	bool bStuns = false;
	/** Heard down the street: people run. */
	bool bLoud = true;
};

/**
 * The detective's weapons and health.
 *
 * Three things can be carried: a service pistol, a shotgun for close,
 * high-risk work, and a taser that puts one person down without hurting
 * them. Each must be drawn and aimed before it fires, each has its own
 * magazine and reserve, and shots are hit-scan from the camera. Health
 * comes back after a few seconds without being hit. No cover system and
 * no melee yet.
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

	/** Moves to the next weapon. Takes a moment, and cancels a reload. */
	void CycleWeapon();

	/** Refills every weapon, as from the trunk of the police car. */
	void Restock();

	EUOWeapon GetWeapon() const { return CurrentWeapon; }
	const TCHAR* GetWeaponName() const { return GetSpec(CurrentWeapon).Name; }
	static const FUOWeaponSpec& GetSpec(EUOWeapon Weapon);

	bool IsWeaponDrawn() const { return bWeaponDrawn; }
	bool IsAiming() const { return bWeaponDrawn && bAiming; }
	bool IsReloading() const { return ReloadRemaining > 0.0f; }
	float GetHealth() const { return Health; }
	int32 GetAmmoInMagazine() const { return AmmoInMagazine[static_cast<int32>(CurrentWeapon)]; }
	int32 GetAmmoInReserve() const { return AmmoInReserve[static_cast<int32>(CurrentWeapon)]; }

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float MaxHealth = 100.0f;

	/** Seconds without being hit before health starts to return. */
	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float RegenDelay = 5.0f;

	UPROPERTY(EditAnywhere, Category = "Under Oath|Combat")
	float RegenPerSecond = 14.0f;

private:
	float Health = 100.0f;
	EUOWeapon CurrentWeapon = EUOWeapon::Pistol;
	int32 AmmoInMagazine[static_cast<int32>(EUOWeapon::Count)] = {};
	int32 AmmoInReserve[static_cast<int32>(EUOWeapon::Count)] = {};
	float SinceLastHit = 100.0f;
	float ShotCooldown = 0.0f;
	float ReloadRemaining = 0.0f;
	bool bWeaponDrawn = false;
	bool bAiming = false;
};
