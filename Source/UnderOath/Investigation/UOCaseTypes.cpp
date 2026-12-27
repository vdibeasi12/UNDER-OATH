#include "Investigation/UOCaseTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FString CaseReadString(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid())
		{
			Json->TryGetStringField(Field, Text);
		}
		return Text;
	}
}

int32 FUOCaseDef::CountCollected(const FUOPersistentState& State) const
{
	int32 Count = 0;
	for (const FUOEvidenceDef& Item : Evidence)
	{
		if (State.HasEvidence(Item.Id))
		{
			++Count;
		}
	}
	return Count;
}

bool FUOCaseDef::ParseJson(const FString& JsonText, FUOCaseDef& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUOCaseDef();

	const FString CaseId = CaseReadString(Root, TEXT("id"));
	const FString Title = CaseReadString(Root, TEXT("title"));
	if (CaseId.IsEmpty() || Title.IsEmpty())
	{
		OutError = TEXT("a case needs \"id\" and \"title\"");
		return false;
	}

	Out.Id = FName(*CaseId);
	Out.Title = FText::FromString(Title);
	Out.Summary = FText::FromString(CaseReadString(Root, TEXT("summary")));

	if (!UOStateRules::ParseConditions(Root, TEXT("conditions"), Out.Conditions, OutError))
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
	if (Root->TryGetArrayField(TEXT("evidence"), Items) && Items)
	{
		for (const TSharedPtr<FJsonValue>& Item : *Items)
		{
			const TSharedPtr<FJsonObject> ItemJson = UOStateRules::AsObject(Item);
			const FString EvidenceId = CaseReadString(ItemJson, TEXT("id"));
			const FString EvidenceName = CaseReadString(ItemJson, TEXT("name"));
			if (EvidenceId.IsEmpty() || EvidenceName.IsEmpty())
			{
				OutError = TEXT("every evidence entry needs \"id\" and \"name\"");
				return false;
			}

			FUOEvidenceDef Def;
			Def.Id = FName(*EvidenceId);
			Def.CaseId = Out.Id;
			Def.Name = FText::FromString(EvidenceName);
			Def.Description = FText::FromString(CaseReadString(ItemJson, TEXT("description")));

			for (const FUOEvidenceDef& Existing : Out.Evidence)
			{
				if (Existing.Id == Def.Id)
				{
					OutError = FString::Printf(TEXT("evidence id \"%s\" is used twice"), *EvidenceId);
					return false;
				}
			}
			Out.Evidence.Add(MoveTemp(Def));
		}
	}

	return true;
}
