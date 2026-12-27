#include "Organizations/UOOrganizationTypes.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FText OrgReadText(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid())
		{
			Json->TryGetStringField(Field, Text);
		}
		return FText::FromString(Text);
	}
}

bool FUOOrganizationDef::IsKnown(const FUOPersistentState& State) const
{
	return FUOStateCondition::AllPass(KnownWhen, State);
}

bool FUOOrganizationDef::ParseJson(const FString& JsonText, FUOOrganizationDef& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUOOrganizationDef();

	FString OrgId;
	Root->TryGetStringField(TEXT("id"), OrgId);
	Out.Name = OrgReadText(Root, TEXT("name"));
	if (OrgId.IsEmpty() || Out.Name.IsEmpty())
	{
		OutError = TEXT("an organization needs \"id\" and \"name\"");
		return false;
	}

	Out.Id = FName(*OrgId);
	Out.Kind = OrgReadText(Root, TEXT("kind"));
	Out.Leader = OrgReadText(Root, TEXT("leader"));
	Out.Business = OrgReadText(Root, TEXT("business"));
	Out.Territory = OrgReadText(Root, TEXT("territory"));
	Out.Summary = OrgReadText(Root, TEXT("summary"));

	double OrderNumber = 0.0;
	if (Root->TryGetNumberField(TEXT("order"), OrderNumber))
	{
		Out.Order = FMath::RoundToInt32(OrderNumber);
	}

	return UOStateRules::ParseConditions(Root, TEXT("known_when"), Out.KnownWhen, OutError);
}
