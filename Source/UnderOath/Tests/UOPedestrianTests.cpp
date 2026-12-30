#include "CoreMinimal.h"
#include "Core/UODataFiles.h"
#include "Misc/AutomationTest.h"
#include "World/UOAmbientLife.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOPedestrianFilesTest,
	"UnderOath.Pedestrians.BaseGameFilesAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOPedestrianFilesTest::RunTest(const FString& Parameters)
{
	TArray<UODataFiles::FLoadedFile> Files;
	UODataFiles::LoadJsonFiles(TEXT("Pedestrians"), Files);
	TestTrue(TEXT("There are several kinds of pedestrian"), Files.Num() >= 6);

	TSet<EUOPedestrianManner> Manners;
	for (const UODataFiles::FLoadedFile& File : Files)
	{
		FUOPedestrianType Type;
		FString Error;
		if (!FUOPedestrianType::ParseJson(File.Text, Type, Error))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
			continue;
		}
		Manners.Add(Type.Manner);
		TestTrue(*FString::Printf(TEXT("%s has something to say when bumped"), *Type.Id.ToString()), Type.BumpLines.Num() > 0);
		TestTrue(*FString::Printf(TEXT("%s has something to say to a driver"), *Type.Id.ToString()), Type.CarLines.Num() > 0);
		TestTrue(*FString::Printf(TEXT("%s walks at a sensible pace"), *Type.Id.ToString()), Type.SpeedMax >= Type.SpeedMin);
	}
	TestEqual(TEXT("All four manners are used"), Manners.Num(), 4);

	FUOPedestrianType Bad;
	FString BadError;
	TestFalse(TEXT("An unknown manner is rejected"), FUOPedestrianType::ParseJson(TEXT("{\"id\":\"x\",\"name\":\"X\",\"manner\":\"sleepy\"}"), Bad, BadError));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
