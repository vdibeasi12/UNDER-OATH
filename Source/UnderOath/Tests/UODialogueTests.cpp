#include "CoreMinimal.h"
#include "Core/UOGameTypes.h"
#include "Core/UOStateRules.h"
#include "Dialogue/UODialogueLibrary.h"
#include "Dialogue/UODialogueTypes.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	const TCHAR* DialogueTestJson = TEXT(R"JSON(
{
  "id": "test_talk",
  "start": "first",
  "starts": [
    { "node": "second_visit", "conditions": [ { "type": "decision", "decision": "T_Pick", "choice": "Honest" } ] }
  ],
  "nodes": [
    {
      "id": "first",
      "speaker": "Tester",
      "text": "Pick one.",
      "choices": [
        {
          "text": "Honest answer",
          "effects": [
            { "type": "decision", "mission": "T", "decision": "T_Pick", "choice": "Honest" },
            { "type": "reputation", "stat": "PoliceIntegrity", "amount": 10 }
          ],
          "next": "done"
        },
        {
          "text": "Only for the trusted",
          "conditions": [ { "type": "reputation_min", "stat": "DepartmentTrust", "amount": 90 } ],
          "next": "done"
        }
      ]
    },
    { "id": "done", "speaker": "Tester", "text": "Noted.", "effects": [ { "type": "discovery", "id": "test_done" } ] },
    { "id": "second_visit", "speaker": "Tester", "text": "You again." }
  ]
}
)JSON");
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUODialogueParseTest,
	"UnderOath.Dialogue.ParseAndRun",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUODialogueParseTest::RunTest(const FString& Parameters)
{
	FUODialogue Dialogue;
	FString Error;
	if (!TestTrue(TEXT("Test dialogue parses"), FUODialogue::ParseJson(DialogueTestJson, Dialogue, Error)))
	{
		AddError(Error);
		return false;
	}

	TestEqual(TEXT("Three nodes"), Dialogue.Nodes.Num(), 3);

	FUOPersistentState State;
	TestEqual(TEXT("Fresh state starts at the default node"), Dialogue.ResolveStart(State), FName(TEXT("first")));

	const FUODialogueNode* First = Dialogue.FindNode(TEXT("first"));
	if (!TestNotNull(TEXT("First node exists"), First))
	{
		return false;
	}
	TestEqual(TEXT("Two choices"), First->Choices.Num(), 2);
	TestTrue(TEXT("Unconditional choice is available"), FUOStateCondition::AllPass(First->Choices[0].Conditions, State));
	TestFalse(TEXT("Gated choice is hidden at 50 trust"), FUOStateCondition::AllPass(First->Choices[1].Conditions, State));

	State.ModifyReputation(EUOReputationStat::DepartmentTrust, 45);
	TestTrue(TEXT("Gated choice appears at 95 trust"), FUOStateCondition::AllPass(First->Choices[1].Conditions, State));

	FUOStateEffect::ApplyAll(First->Choices[0].Effects, State);
	TestTrue(TEXT("Choice recorded the decision"), State.HasChoice(TEXT("T_Pick"), TEXT("Honest")));
	TestEqual(TEXT("Choice moved integrity"), State.GetReputation(EUOReputationStat::PoliceIntegrity), 60);

	const FUODialogueNode* Done = Dialogue.FindNode(First->Choices[0].Next);
	if (!TestNotNull(TEXT("Next node exists"), Done))
	{
		return false;
	}
	FUOStateEffect::ApplyAll(Done->Effects, State);
	TestTrue(TEXT("Node effect recorded the discovery"), State.HasDiscovery(TEXT("test_done")));

	TestEqual(TEXT("Second visit opens on the remembered branch"), Dialogue.ResolveStart(State), FName(TEXT("second_visit")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUODialogueValidationTest,
	"UnderOath.Dialogue.RejectsBadFiles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUODialogueValidationTest::RunTest(const FString& Parameters)
{
	FUODialogue Dialogue;
	FString Error;

	TestFalse(TEXT("Broken JSON is rejected"), FUODialogue::ParseJson(TEXT("{ \"id\": "), Dialogue, Error));
	TestFalse(TEXT("Missing nodes is rejected"), FUODialogue::ParseJson(TEXT("{ \"id\": \"x\", \"start\": \"a\" }"), Dialogue, Error));
	TestFalse(TEXT("Unknown start is rejected"), FUODialogue::ParseJson(
		TEXT("{ \"id\": \"x\", \"start\": \"missing\", \"nodes\": [ { \"id\": \"a\", \"text\": \"hi\" } ] }"), Dialogue, Error));
	TestFalse(TEXT("Dangling next is rejected"), FUODialogue::ParseJson(
		TEXT("{ \"id\": \"x\", \"start\": \"a\", \"nodes\": [ { \"id\": \"a\", \"text\": \"hi\", \"next\": \"nowhere\" } ] }"), Dialogue, Error));
	TestFalse(TEXT("Unknown stat is rejected"), FUODialogue::ParseJson(
		TEXT("{ \"id\": \"x\", \"start\": \"a\", \"nodes\": [ { \"id\": \"a\", \"text\": \"hi\", \"effects\": [ { \"type\": \"reputation\", \"stat\": \"Luck\", \"amount\": 1 } ] } ] }"), Dialogue, Error));
	TestTrue(TEXT("Minimal valid file is accepted"), FUODialogue::ParseJson(
		TEXT("{ \"id\": \"x\", \"start\": \"a\", \"nodes\": [ { \"id\": \"a\", \"text\": \"hi\" } ] }"), Dialogue, Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FUOBaseDialogueFilesTest,
	"UnderOath.Dialogue.BaseGameFilesAreValid",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FUOBaseDialogueFilesTest::RunTest(const FString& Parameters)
{
	TArray<FString> Files;
	IFileManager::Get().FindFilesRecursive(Files, *UUODialogueLibrary::GetBaseDialogueDir(), TEXT("*.json"), true, false);
	TestTrue(TEXT("Base game ships at least one dialogue file"), Files.Num() > 0);

	for (const FString& File : Files)
	{
		FString JsonText;
		FUODialogue Dialogue;
		FString Error;
		const bool bLoaded = FFileHelper::LoadFileToString(JsonText, *File);
		const bool bParsed = bLoaded && FUODialogue::ParseJson(JsonText, Dialogue, Error);
		if (!bParsed)
		{
			AddError(FString::Printf(TEXT("%s: %s"), *File, bLoaded ? *Error : TEXT("could not be read")));
		}
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
