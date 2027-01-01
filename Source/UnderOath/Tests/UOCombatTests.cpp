#include "CoreMinimal.h"
#include "Combat/UOCombatComponent.h"
#include "Figures/UOHumanFigureComponent.h"
#include "Partner/UOBackup.h"
#include "Partner/UOPartnerCharacter.h"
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
	FUOFigureTest,
	"UnderOath.Figures.LimbsAndStride",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOFigureTest::RunTest(const FString& Parameters)
{
	const FVector Shoulder(0.0, 27.0, FUOFigureMath::ShoulderHeight());
	const float Arm = FUOFigureMath::ArmLength();

	const FVector Hanging = FUOFigureMath::LimbCentre(Shoulder, Arm, 0.0f);
	TestTrue(TEXT("An arm at rest hangs below the shoulder"), Hanging.Z < Shoulder.Z && FMath::IsNearlyZero(Hanging.X, 0.01));

	const FVector Forward = FUOFigureMath::LimbCentre(Shoulder, Arm, 90.0f);
	TestTrue(TEXT("An aiming arm points forward"), Forward.X > 20.0 && FMath::IsNearlyEqual(Forward.Z, Shoulder.Z, 0.5));

	const FVector Raised = FUOFigureMath::LimbCentre(Shoulder, Arm, 180.0f);
	TestTrue(TEXT("A raised arm is above the shoulder"), Raised.Z > Shoulder.Z + 20.0);

	TestTrue(TEXT("The legs reach the ground from the hip"), FMath::IsNearlyEqual(FUOFigureMath::HipHeight(), FUOFigureMath::LegLength(), 0.5f));
	TestTrue(TEXT("The figure is a person's height"), FUOFigureMath::TotalHeight() > 165.0f && FUOFigureMath::TotalHeight() < 195.0f);

	TestTrue(TEXT("Nothing swings when standing still"), FMath::IsNearlyZero(FUOFigureMath::SwingDegrees(1.0f, 0.0f)));
	TestTrue(TEXT("Limbs swing when walking"), FMath::Abs(FUOFigureMath::SwingDegrees(PI * 0.5f, 200.0f)) > 5.0f);
	TestTrue(TEXT("A run has a longer stride than a walk"), FMath::Abs(FUOFigureMath::SwingDegrees(PI * 0.5f, 600.0f)) > FMath::Abs(FUOFigureMath::SwingDegrees(PI * 0.5f, 150.0f)));
	TestTrue(TEXT("A stride never folds a leg past sixty degrees"), FMath::Abs(FUOFigureMath::SwingDegrees(PI * 0.5f, 5000.0f)) < 60.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOPartnerTest,
	"UnderOath.Partner.FollowAndFight",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOPartnerTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("Beside the detective, she stands still"), FMath::IsNearlyZero(FUOPartnerMath::FollowSpeed(100.0f)));
	TestTrue(TEXT("A little behind, she walks"), FUOPartnerMath::FollowSpeed(500.0f) > 0.0f);
	TestTrue(TEXT("A long way behind, she runs"), FUOPartnerMath::FollowSpeed(2000.0f) > FUOPartnerMath::FollowSpeed(500.0f));
	TestTrue(TEXT("She runs faster than the detective walks away"), FUOPartnerMath::FollowSpeed(2000.0f) > 500.0f);

	TestTrue(TEXT("She shoots better up close"), FUOPartnerMath::HitChance(300.0f, 50) > FUOPartnerMath::HitChance(2500.0f, 50));
	TestTrue(TEXT("She shoots better for a partner she trusts"), FUOPartnerMath::HitChance(800.0f, 90) > FUOPartnerMath::HitChance(800.0f, 10));
	TestTrue(TEXT("She never cannot hit"), FUOPartnerMath::HitChance(100000.0f, 0) > 0.0f);
	TestTrue(TEXT("She never cannot miss"), FUOPartnerMath::HitChance(0.0f, 100) < 1.0f);

	FUOPersistentState State;
	State.Reset();
	TestFalse(TEXT("She is not riding along at the start"), State.IsGearOn(AUOPartnerCharacter::AlongFlag()));

	TestTrue(TEXT("Backup comes when nobody has asked lately"), FUOBackupRules::MayRequestBackup(1000.0f));
	TestFalse(TEXT("Backup does not come twice in a row"), FUOBackupRules::MayRequestBackup(10.0f));
	TestFalse(TEXT("SWAT does not roll for one man"), FUOBackupRules::MayRequestSwat(1, 1000.0f));
	TestTrue(TEXT("SWAT rolls for two armed suspects"), FUOBackupRules::MayRequestSwat(2, 1000.0f));
	TestFalse(TEXT("SWAT does not roll twice in a row"), FUOBackupRules::MayRequestSwat(5, 10.0f));
	TestTrue(TEXT("SWAT brings more officers than patrol"), FUOBackupRules::SwatOfficers() > FUOBackupRules::BackupOfficers());
	TestTrue(TEXT("SWAT takes longer to arrive"), FUOBackupRules::SwatDelay() > FUOBackupRules::BackupDelay());
	TestTrue(TEXT("SWAT shoots better than patrol"), FUOPartnerMath::HitChance(1000.0f, FUOBackupRules::Skill(true)) > FUOPartnerMath::HitChance(1000.0f, FUOBackupRules::Skill(false)));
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
