#include "Combat/UOCombatComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/UOEnemyCharacter.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UnderOath.h"
#include "World/UOAmbientLife.h"

float FUOCombatMath::EnemyHitChance(float DistanceCm, bool bTargetCrouched, bool bTargetMovingFast)
{
	// About 70% point blank, falling to a floor at long range.
	float Chance = FMath::Clamp(0.72f - DistanceCm / 3400.0f, 0.1f, 0.72f);
	if (bTargetCrouched)
	{
		Chance *= 0.6f;
	}
	if (bTargetMovingFast)
	{
		Chance *= 0.7f;
	}
	return Chance;
}

const FUOWeaponSpec& UUOCombatComponent::GetSpec(EUOWeapon Weapon)
{
	//                                   name          mag  reserve  damage  pellets  spread  interval  reload  range    stuns  loud
	static const FUOWeaponSpec Pistol  { TEXT("PISTOL"),  12,  48,      34.0f,  1,       0.0f,   0.28f,    1.6f,   9000.0f, false, true };
	static const FUOWeaponSpec Shotgun { TEXT("SHOTGUN"), 6,   18,      15.0f,  8,       4.5f,   0.95f,   2.6f,   2600.0f, false, true };
	static const FUOWeaponSpec Taser   { TEXT("TASER"),   1,   5,       0.0f,   1,       0.0f,   0.5f,    2.0f,   750.0f,  true,  false };
	switch (Weapon)
	{
	case EUOWeapon::Shotgun: return Shotgun;
	case EUOWeapon::Taser:   return Taser;
	default:                 return Pistol;
	}
}

UUOCombatComponent::UUOCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	Restock();
}

void UUOCombatComponent::Restock()
{
	for (int32 Index = 0; Index < static_cast<int32>(EUOWeapon::Count); ++Index)
	{
		const FUOWeaponSpec& Spec = GetSpec(static_cast<EUOWeapon>(Index));
		AmmoInMagazine[Index] = Spec.MagazineSize;
		AmmoInReserve[Index] = Spec.StartingReserve;
	}
	ReloadRemaining = 0.0f;
}

void UUOCombatComponent::CycleWeapon()
{
	CurrentWeapon = static_cast<EUOWeapon>((static_cast<int32>(CurrentWeapon) + 1) % static_cast<int32>(EUOWeapon::Count));
	ReloadRemaining = 0.0f;
	// A moment to get the new one up.
	ShotCooldown = FMath::Max(ShotCooldown, 0.4f);
}

void UUOCombatComponent::ResetForNewLife()
{
	Health = MaxHealth;
	Restock();
	CurrentWeapon = EUOWeapon::Pistol;
	SinceLastHit = RegenDelay;
	ShotCooldown = 0.0f;
	ReloadRemaining = 0.0f;
	bWeaponDrawn = false;
	bAiming = false;
}

void UUOCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ShotCooldown = FMath::Max(ShotCooldown - DeltaTime, 0.0f);

	if (ReloadRemaining > 0.0f)
	{
		ReloadRemaining -= DeltaTime;
		if (ReloadRemaining <= 0.0f)
		{
			ReloadRemaining = 0.0f;
			const int32 Slot = static_cast<int32>(CurrentWeapon);
			const int32 Wanted = GetSpec(CurrentWeapon).MagazineSize - AmmoInMagazine[Slot];
			const int32 Moved = FMath::Min(Wanted, AmmoInReserve[Slot]);
			AmmoInMagazine[Slot] += Moved;
			AmmoInReserve[Slot] -= Moved;
		}
	}

	SinceLastHit += DeltaTime;
	if (Health > 0.0f && Health < MaxHealth && SinceLastHit >= RegenDelay)
	{
		Health = FMath::Min(Health + RegenPerSecond * DeltaTime, MaxHealth);
	}
}

void UUOCombatComponent::SetWeaponDrawn(bool bDrawn)
{
	bWeaponDrawn = bDrawn;
	if (!bDrawn)
	{
		bAiming = false;
		ReloadRemaining = 0.0f;
	}
}

void UUOCombatComponent::SetAiming(bool bWantsAim)
{
	bAiming = bWantsAim;
}

void UUOCombatComponent::StartReload()
{
	const FUOWeaponSpec& Spec = GetSpec(CurrentWeapon);
	const int32 Slot = static_cast<int32>(CurrentWeapon);
	if (bWeaponDrawn && ReloadRemaining <= 0.0f && AmmoInMagazine[Slot] < Spec.MagazineSize && AmmoInReserve[Slot] > 0)
	{
		ReloadRemaining = Spec.ReloadSeconds;
	}
}

bool UUOCombatComponent::TryFire()
{
	if (!IsAiming() || ShotCooldown > 0.0f || ReloadRemaining > 0.0f)
	{
		return false;
	}

	const FUOWeaponSpec& Spec = GetSpec(CurrentWeapon);
	const int32 Slot = static_cast<int32>(CurrentWeapon);
	if (AmmoInMagazine[Slot] <= 0)
	{
		StartReload();
		return false;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PlayerController = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;
	UWorld* World = GetWorld();
	if (!OwnerPawn || !PlayerController || !PlayerController->PlayerCameraManager || !World)
	{
		return false;
	}

	--AmmoInMagazine[Slot];
	ShotCooldown = Spec.ShotInterval;
	if (Spec.bLoud)
	{
		AUOAmbientLife::ReportGunshot(this, OwnerPawn->GetActorLocation());
	}

	// The shot goes where the camera's centre dot points. A shotgun sends several, spread over a cone.
	const FVector CameraLocation = PlayerController->PlayerCameraManager->GetCameraLocation();
	const FVector AimDirection = PlayerController->PlayerCameraManager->GetCameraRotation().Vector();
	const FVector Muzzle = OwnerPawn->GetActorLocation() + FVector(0.0, 0.0, 45.0) + OwnerPawn->GetActorForwardVector() * 55.0;
	const FColor TracerColor = Spec.bStuns ? FColor(120, 190, 255) : FColor(255, 230, 140);
	FCollisionQueryParams Params(FName(TEXT("UOPlayerShot")), false, OwnerPawn);

	for (int32 Pellet = 0; Pellet < Spec.Pellets; ++Pellet)
	{
		const FVector PelletDirection = Spec.SpreadDegrees > 0.0f
			? FMath::VRandCone(AimDirection, FMath::DegreesToRadians(Spec.SpreadDegrees))
			: AimDirection;
		const FVector TraceEnd = CameraLocation + PelletDirection * Spec.Range;

		FHitResult Hit;
		const bool bHit = World->LineTraceSingleByChannel(Hit, CameraLocation, TraceEnd, ECC_Visibility, Params);
		const FVector ImpactPoint = bHit ? Hit.ImpactPoint : TraceEnd;

		// A short-lived line from the hand to the impact, so the shot can be seen.
		DrawDebugLine(World, Muzzle, ImpactPoint, TracerColor, false, Spec.bStuns ? 0.25f : 0.08f, 0, 2.5f);
		if (bHit)
		{
			DrawDebugPoint(World, ImpactPoint, 9.0f, FColor(255, 255, 255), false, 0.25f);
		}

		if (AUOEnemyCharacter* Enemy = bHit ? Cast<AUOEnemyCharacter>(Hit.GetActor()) : nullptr)
		{
			if (Spec.bStuns)
			{
				Enemy->TakeTaser();
			}
			else
			{
				Enemy->TakeShot(Spec.Damage);
			}
		}
	}

	if (AmmoInMagazine[Slot] <= 0)
	{
		StartReload();
	}
	return true;
}

bool UUOCombatComponent::ApplyDamage(float Amount)
{
	if (Health <= 0.0f || Amount <= 0.0f)
	{
		return false;
	}

	Health = FMath::Max(Health - Amount, 0.0f);
	SinceLastHit = 0.0f;
	return Health <= 0.0f;
}
