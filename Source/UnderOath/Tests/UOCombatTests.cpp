#include "CoreMinimal.h"
#include "Combat/UOCombatComponent.h"
#include "Misc/AutomationTest.h"
#include "World/UOCoverZone.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCombatHitChanceTest,
	"UnderOath.Combat.EnemyHitChance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCombatHitChanceTest::RunTest(const FString& Parameters)
{
	const float Close = FUOCombatMath::EnemyHitChance(300.0f, false, false);
	const float Far = FUOCombatMath::EnemyHitChance(2500.0f, false, false);
	TestTrue(TEXT("Closer is more dangerous"), Close > Far);
	TestTrue(TEXT("Never a certain hit"), Close < 0.8f);
	TestTrue(TEXT("Never a certain miss"), FUOCombatMath::EnemyHitChance(100000.0f, true, true) > 0.0f);
	TestTrue(TEXT("Crouching helps"), FUOCombatMath::EnemyHitChance(900.0f, true, false) < FUOCombatMath::EnemyHitChance(900.0f, false, false));
	TestTrue(TEXT("Moving fast helps"), FUOCombatMath::EnemyHitChance(900.0f, false, true) < FUOCombatMath::EnemyHitChance(900.0f, false, false));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOWeaponSpecsTest,
	"UnderOath.Combat.WeaponSpecs",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOWeaponSpecsTest::RunTest(const FString& Parameters)
{
	const FUOWeaponSpec& Pistol = UUOCombatComponent::GetSpec(EUOWeapon::Pistol);
	const FUOWeaponSpec& Shotgun = UUOCombatComponent::GetSpec(EUOWeapon::Shotgun);
	const FUOWeaponSpec& Taser = UUOCombatComponent::GetSpec(EUOWeapon::Taser);

	for (int32 Index = 0; Index < static_cast<int32>(EUOWeapon::Count); ++Index)
	{
		const FUOWeaponSpec& Spec = UUOCombatComponent::GetSpec(static_cast<EUOWeapon>(Index));
		TestTrue(TEXT("Every weapon has a name"), FString(Spec.Name).Len() > 0);
		TestTrue(TEXT("Every weapon holds at least one round"), Spec.MagazineSize >= 1);
		TestTrue(TEXT("Every weapon fires at least one trace"), Spec.Pellets >= 1);
		TestTrue(TEXT("Every weapon has a range"), Spec.Range > 0.0f);
	}

	TestTrue(TEXT("A shotgun blast up close does more than a pistol round"), Shotgun.Damage * Shotgun.Pellets > Pistol.Damage);
	TestTrue(TEXT("The shotgun is a short-range weapon"), Shotgun.Range < Pistol.Range);
	TestTrue(TEXT("The shotgun fires more slowly"), Shotgun.ShotInterval > Pistol.ShotInterval);
	TestTrue(TEXT("The taser stuns"), Taser.bStuns);
	TestTrue(TEXT("The taser does no damage"), Taser.Damage <= 0.0f);
	TestFalse(TEXT("The taser does not panic the street"), Taser.bLoud);
	TestTrue(TEXT("The taser means getting close"), Taser.Range < 1000.0f);
	TestFalse(TEXT("The pistol and shotgun do not stun"), Pistol.bStuns || Shotgun.bStuns);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCoverSuspicionTest,
	"UnderOath.Undercover.SuspicionRate",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCoverSuspicionTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Walking calmly lowers suspicion"), FUOCoverMath::SuspicionRate(false, false, false, false) < 0.0f);
	TestTrue(TEXT("A drawn weapon raises it"), FUOCoverMath::SuspicionRate(true, false, false, false) > 0.0f);
	TestTrue(TEXT("Aiming is worse than carrying"), FUOCoverMath::SuspicionRate(true, true, false, false) > FUOCoverMath::SuspicionRate(true, false, false, false));
	TestTrue(TEXT("Running raises it a little"), FUOCoverMath::SuspicionRate(false, false, true, false) > 0.0f);
	TestTrue(TEXT("A police car raises it"), FUOCoverMath::SuspicionRate(false, false, false, true) > 0.0f);
	TestTrue(TEXT("A police radio left on raises it on foot"), FUOCoverMath::SuspicionRate(false, false, false, false, true, false) > 0.0f);
	TestTrue(TEXT("A wire stops it draining"), FUOCoverMath::SuspicionRate(false, false, false, false, false, true) > 0.0f);
	TestTrue(TEXT("A wire alone leaves time to get a recording"), 100.0f / FUOCoverMath::SuspicionRate(false, false, false, false, false, true) > FUOCoverMath::WireSecondsNeeded());

	FUOPersistentState GearState;
	GearState.Reset();
	TestTrue(TEXT("The radio starts on"), GearState.IsGearOn(FName(TEXT("radio"))));
	TestFalse(TEXT("The wire starts off"), GearState.IsGearOn(FName(TEXT("wire"))));
	FUOStateEffect WireOn;
	WireOn.Type = EUOEffectType::GearOn;
	WireOn.Id = FName(TEXT("wire"));
	WireOn.Apply(GearState);
	TestTrue(TEXT("A gear effect puts the wire on"), FUOStateCondition::Make(EUOConditionType::GearOn, FName(TEXT("wire"))).Evaluate(GearState));
	GearState.SetGear(FName(TEXT("radio")), false);
	TestTrue(TEXT("The radio can be turned off"), FUOStateCondition::Make(EUOConditionType::GearOff, FName(TEXT("radio"))).Evaluate(GearState));

	TestEqual(TEXT("A new detective has some cash"), GearState.Cash, FUOPersistentState::StartingCash());
	FUOStateEffect Spend;
	Spend.Type = EUOEffectType::Cash;
	Spend.Amount = -100000;
	Spend.Apply(GearState);
	TestEqual(TEXT("Cash cannot go below zero"), GearState.Cash, 0);
	FUOStateCondition CanPay;
	CanPay.Type = EUOConditionType::CashMin;
	CanPay.Amount = 20;
	TestFalse(TEXT("An empty wallet cannot pay"), CanPay.Evaluate(GearState));
	GearState.ModifyCash(FUOPersistentState::MissionPay());
	TestTrue(TEXT("After payday it can"), CanPay.Evaluate(GearState));

	TestTrue(TEXT("A drawn weapon blows a cover in a few seconds, not instantly"), FUOCoverMath::SuspicionRate(true, false, false, false) < 100.0f);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
