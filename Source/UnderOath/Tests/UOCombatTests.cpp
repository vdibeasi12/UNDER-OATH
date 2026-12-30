#include "CoreMinimal.h"
#include "Combat/UOCombatComponent.h"
#include "Misc/AutomationTest.h"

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

#endif // WITH_DEV_AUTOMATION_TESTS
