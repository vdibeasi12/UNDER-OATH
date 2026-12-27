#include "Dialogue/UODialogueTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FName DialogueReadName(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid() && Json->TryGetStringField(Field, Text) && !Text.IsEmpty())
		{
			return FName(*Text);
		}
		return NAME_None;
	}

	FText DialogueReadText(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid() && Json->TryGetStringField(Field, Text))
		{
			return FText::FromString(Text);
		}
		return FText::GetEmpty();
	}

	bool DialogueParseNode(const TSharedPtr<FJsonObject>& Json, FUODialogueNode& Out, FString& OutError)
	{
		Out.Id = DialogueReadName(Json, TEXT("id"));
		if (Out.Id.IsNone())
		{
			OutError = TEXT("a node is missing \"id\"");
			return false;
		}

		Out.Speaker = DialogueReadText(Json, TEXT("speaker"));
		Out.Text = DialogueReadText(Json, TEXT("text"));
		Out.Next = DialogueReadName(Json, TEXT("next"));

		if (Out.Text.IsEmpty())
		{
			OutError = FString::Printf(TEXT("node \"%s\" has no \"text\""), *Out.Id.ToString());
			return false;
		}

		FString RuleError;
		if (!UOStateRules::ParseEffects(Json, TEXT("effects"), Out.Effects, RuleError))
		{
			OutError = FString::Printf(TEXT("node \"%s\": %s"), *Out.Id.ToString(), *RuleError);
			return false;
		}

		const TArray<TSharedPtr<FJsonValue>>* ChoiceItems = nullptr;
		if (Json->TryGetArrayField(TEXT("choices"), ChoiceItems) && ChoiceItems)
		{
			for (const TSharedPtr<FJsonValue>& Item : *ChoiceItems)
			{
				const TSharedPtr<FJsonObject> ChoiceJson = UOStateRules::AsObject(Item);
				if (!ChoiceJson.IsValid())
				{
					OutError = FString::Printf(TEXT("node \"%s\": a choice is not an object"), *Out.Id.ToString());
					return false;
				}

				FUODialogueChoice Choice;
				Choice.Text = DialogueReadText(ChoiceJson, TEXT("text"));
				Choice.Next = DialogueReadName(ChoiceJson, TEXT("next"));
				if (Choice.Text.IsEmpty())
				{
					OutError = FString::Printf(TEXT("node \"%s\": a choice has no \"text\""), *Out.Id.ToString());
					return false;
				}
				if (!UOStateRules::ParseConditions(ChoiceJson, TEXT("conditions"), Choice.Conditions, RuleError)
					|| !UOStateRules::ParseEffects(ChoiceJson, TEXT("effects"), Choice.Effects, RuleError))
				{
					OutError = FString::Printf(TEXT("node \"%s\", choice \"%s\": %s"), *Out.Id.ToString(), *Choice.Text.ToString(), *RuleError);
					return false;
				}
				Out.Choices.Add(MoveTemp(Choice));
			}
		}

		return true;
	}
}

const FUODialogueNode* FUODialogue::FindNode(FName NodeId) const
{
	return NodeId.IsNone() ? nullptr : Nodes.Find(NodeId);
}

FName FUODialogue::ResolveStart(const FUOPersistentState& State) const
{
	for (const FUODialogueStart& Start : Starts)
	{
		if (FUOStateCondition::AllPass(Start.Conditions, State))
		{
			return Start.Node;
		}
	}
	return DefaultStart;
}

bool FUODialogue::ParseJson(const FString& JsonText, FUODialogue& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUODialogue();
	Out.Id = DialogueReadName(Root, TEXT("id"));
	if (Out.Id.IsNone())
	{
		OutError = TEXT("missing \"id\"");
		return false;
	}

	Out.DefaultStart = DialogueReadName(Root, TEXT("start"));

	const TArray<TSharedPtr<FJsonValue>>* NodeItems = nullptr;
	if (!Root->TryGetArrayField(TEXT("nodes"), NodeItems) || !NodeItems || NodeItems->Num() == 0)
	{
		OutError = TEXT("missing or empty \"nodes\" array");
		return false;
	}

	for (const TSharedPtr<FJsonValue>& Item : *NodeItems)
	{
		const TSharedPtr<FJsonObject> NodeJson = UOStateRules::AsObject(Item);
		if (!NodeJson.IsValid())
		{
			OutError = TEXT("an entry in \"nodes\" is not an object");
			return false;
		}

		FUODialogueNode Node;
		if (!DialogueParseNode(NodeJson, Node, OutError))
		{
			return false;
		}
		if (Out.Nodes.Contains(Node.Id))
		{
			OutError = FString::Printf(TEXT("node id \"%s\" is used twice"), *Node.Id.ToString());
			return false;
		}
		const FName NodeId = Node.Id;
		Out.Nodes.Add(NodeId, MoveTemp(Node));
	}

	const TArray<TSharedPtr<FJsonValue>>* StartItems = nullptr;
	if (Root->TryGetArrayField(TEXT("starts"), StartItems) && StartItems)
	{
		for (const TSharedPtr<FJsonValue>& Item : *StartItems)
		{
			const TSharedPtr<FJsonObject> StartJson = UOStateRules::AsObject(Item);
			FUODialogueStart Start;
			Start.Node = DialogueReadName(StartJson, TEXT("node"));
			FString RuleError;
			if (Start.Node.IsNone() || !UOStateRules::ParseConditions(StartJson, TEXT("conditions"), Start.Conditions, RuleError))
			{
				OutError = FString::Printf(TEXT("bad entry in \"starts\": %s"), RuleError.IsEmpty() ? TEXT("missing \"node\"") : *RuleError);
				return false;
			}
			Out.Starts.Add(MoveTemp(Start));
		}
	}

	// Validate every reference so a typo is reported at load time, not mid-conversation.
	if (Out.DefaultStart.IsNone())
	{
		OutError = TEXT("missing \"start\"");
		return false;
	}
	if (!Out.Nodes.Contains(Out.DefaultStart))
	{
		OutError = FString::Printf(TEXT("\"start\" points at unknown node \"%s\""), *Out.DefaultStart.ToString());
		return false;
	}
	for (const FUODialogueStart& Start : Out.Starts)
	{
		if (!Out.Nodes.Contains(Start.Node))
		{
			OutError = FString::Printf(TEXT("\"starts\" points at unknown node \"%s\""), *Start.Node.ToString());
			return false;
		}
	}
	for (const TPair<FName, FUODialogueNode>& Pair : Out.Nodes)
	{
		const FUODialogueNode& Node = Pair.Value;
		if (!Node.Next.IsNone() && !Out.Nodes.Contains(Node.Next))
		{
			OutError = FString::Printf(TEXT("node \"%s\": \"next\" points at unknown node \"%s\""), *Node.Id.ToString(), *Node.Next.ToString());
			return false;
		}
		for (const FUODialogueChoice& Choice : Node.Choices)
		{
			if (!Choice.Next.IsNone() && !Out.Nodes.Contains(Choice.Next))
			{
				OutError = FString::Printf(TEXT("node \"%s\": a choice points at unknown node \"%s\""), *Node.Id.ToString(), *Choice.Next.ToString());
				return false;
			}
		}
	}

	return true;
}
