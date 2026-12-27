#include "CoreMinimal.h"
#include "Core/UODataFiles.h"
#include "Core/UOGameTypes.h"
#include "Core/UOStateRules.h"
#include "Dialogue/UODialogueTypes.h"
#include "Investigation/UOCaseTypes.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOCaseParseTest,
	"UnderOath.Cases.ParseAndCount",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOCaseParseTest::RunTest(const FString& Parameters)
{
	const FString Json = TEXT(
		"{ \"id\": \"test_case\", \"title\": \"Test Case\", \"summary\": \"S\","
		"  \"evidence\": ["
		"    { \"id\": \"ev_a\", \"name\": \"A\", \"description\": \"First\" },"
		"    { \"id\": \"ev_b\", \"name\": \"B\" } ] }");

	FUOCaseDef CaseDef;
	FString Error;
	if (!TestTrue(TEXT("Case parses"), FUOCaseDef::ParseJson(Json, CaseDef, Error)))
	{
		AddError(Error);
		return false;
	}

	TestEqual(TEXT("Two evidence items"), CaseDef.Evidence.Num(), 2);

	FUOPersistentState State;
	TestEqual(TEXT("Nothing collected at the start"), CaseDef.CountCollected(State), 0);
	TestTrue(TEXT("Evidence is added"), State.AddEvidence(TEXT("ev_a")));
	TestFalse(TEXT("The same evidence is not added twice"), State.AddEvidence(TEXT("ev_a")));
	TestEqual(TEXT("One collected"), CaseDef.CountCollected(State), 1);

	FUOStateCondition Has;
	Has.Type = EUOConditionType::Evidence;
	Has.Id = TEXT("ev_b");
	TestFalse(TEXT("Evidence condition fails before collecting"), Has.Evaluate(State));

	FUOStateEffect Give;
	Give.Type = EUOEffectType::Evidence;
	Give.Id = TEXT("ev_b");
	Give.Apply(State);
	TestTrue(TEXT("Evidence effect grants it"), Has.Evaluate(State));
	TestEqual(TEXT("Both collected"), CaseDef.CountCollected(State), 2);

	State.Reset();
	TestEqual(TEXT("Reset clears evidence"), State.Evidence.Num(), 0);

	FUOCaseDef Bad;
	TestFalse(TEXT("A case without a title is rejected"), FUOCaseDef::ParseJson(TEXT("{ \"id\": \"x\" }"), Bad, Error));
	TestFalse(TEXT("Duplicate evidence ids are rejected"), FUOCaseDef::ParseJson(
		TEXT("{ \"id\": \"x\", \"title\": \"T\", \"evidence\": [ { \"id\": \"e\", \"name\": \"N\" }, { \"id\": \"e\", \"name\": \"N\" } ] }"), Bad, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOBaseDataIntegrityTest,
	"UnderOath.Cases.BaseGameDataIsConsistent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOBaseDataIntegrityTest::RunTest(const FString& Parameters)
{
	// Every case file parses, and evidence ids are unique across cases.
	TArray<UODataFiles::FLoadedFile> CaseFiles;
	UODataFiles::LoadJsonFiles(TEXT("Cases"), CaseFiles);
	TestTrue(TEXT("At least one case file exists"), CaseFiles.Num() > 0);

	TSet<FName> KnownEvidence;
	for (const UODataFiles::FLoadedFile& File : CaseFiles)
	{
		FUOCaseDef CaseDef;
		FString Error;
		if (!FUOCaseDef::ParseJson(File.Text, CaseDef, Error))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
			continue;
		}
		for (const FUOEvidenceDef& Item : CaseDef.Evidence)
		{
			KnownEvidence.Add(Item.Id);
		}
	}

	// Every evidence id that a dialogue grants or checks is defined by some case.
	TArray<UODataFiles::FLoadedFile> DialogueFiles;
	UODataFiles::LoadJsonFiles(TEXT("Dialogue"), DialogueFiles);

	for (const UODataFiles::FLoadedFile& File : DialogueFiles)
	{
		FUODialogue Dialogue;
		FString Error;
		if (!FUODialogue::ParseJson(File.Text, Dialogue, Error))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File.Path, *Error));
			continue;
		}

		auto CheckEffects = [this, &KnownEvidence, &File](const TArray<FUOStateEffect>& Effects)
		{
			for (const FUOStateEffect& Effect : Effects)
			{
				if (Effect.Type == EUOEffectType::Evidence && !KnownEvidence.Contains(Effect.Id))
				{
					AddError(FString::Printf(TEXT("%s grants evidence \"%s\" that no case defines."), *File.Path, *Effect.Id.ToString()));
				}
			}
		};
		auto CheckConditions = [this, &KnownEvidence, &File](const TArray<FUOStateCondition>& Conditions)
		{
			for (const FUOStateCondition& Condition : Conditions)
			{
				const bool bEvidenceRule = Condition.Type == EUOConditionType::Evidence || Condition.Type == EUOConditionType::NoEvidence;
				if (bEvidenceRule && !KnownEvidence.Contains(Condition.Id))
				{
					AddError(FString::Printf(TEXT("%s checks evidence \"%s\" that no case defines."), *File.Path, *Condition.Id.ToString()));
				}
			}
		};

		for (const FUODialogueStart& Start : Dialogue.Starts)
		{
			CheckConditions(Start.Conditions);
		}
		for (const TPair<FName, FUODialogueNode>& Pair : Dialogue.Nodes)
		{
			CheckEffects(Pair.Value.Effects);
			for (const FUODialogueChoice& Choice : Pair.Value.Choices)
			{
				CheckConditions(Choice.Conditions);
				CheckEffects(Choice.Effects);
			}
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
