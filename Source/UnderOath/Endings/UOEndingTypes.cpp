#include "Endings/UOEndingTypes.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FText EndingReadText(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid())
		{
			Json->TryGetStringField(Field, Text);
		}
		return FText::FromString(Text);
	}
}

bool FUOEndingDef::IsEligible(const FUOPersistentState& State) const
{
	if (Routes.Num() == 0)
	{
		return true;
	}

	for (const TArray<FUOStateCondition>& Route : Routes)
	{
		if (FUOStateCondition::AllPass(Route, State))
		{
			return true;
		}
	}
	return false;
}

const FUOEndingDef* FUOEndingDef::Choose(const TArray<FUOEndingDef>& SortedEndings, const FUOPersistentState& State)
{
	for (const FUOEndingDef& Ending : SortedEndings)
	{
		if (Ending.IsEligible(State))
		{
			return &Ending;
		}
	}
	return nullptr;
}

bool FUOEndingDef::ParseJson(const FString& JsonText, FUOEndingDef& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUOEndingDef();

	FString EndingId;
	Root->TryGetStringField(TEXT("id"), EndingId);
	Out.Title = EndingReadText(Root, TEXT("title"));
	if (EndingId.IsEmpty() || Out.Title.IsEmpty())
	{
		OutError = TEXT("an ending needs \"id\" and \"title\"");
		return false;
	}

	Out.Id = FName(*EndingId);
	Out.Outcome = EndingReadText(Root, TEXT("outcome"));
	Out.Text = EndingReadText(Root, TEXT("text"));

	double OrderNumber = 0.0;
	if (Root->TryGetNumberField(TEXT("order"), OrderNumber))
	{
		Out.Order = FMath::RoundToInt32(OrderNumber);
	}

	const TArray<TSharedPtr<FJsonValue>>* RouteArray = nullptr;
	if (Root->TryGetArrayField(TEXT("routes"), RouteArray) && RouteArray)
	{
		for (const TSharedPtr<FJsonValue>& RouteValue : *RouteArray)
		{
			const TSharedPtr<FJsonObject>* RouteJson = nullptr;
			if (!RouteValue.IsValid() || !RouteValue->TryGetObject(RouteJson) || !RouteJson || !RouteJson->IsValid())
			{
				OutError = TEXT("each route must be an object with a \"conditions\" list");
				return false;
			}

			TArray<FUOStateCondition> Route;
			if (!UOStateRules::ParseConditions(*RouteJson, TEXT("conditions"), Route, OutError))
			{
				return false;
			}
			if (Route.Num() == 0)
			{
				OutError = TEXT("a route with no conditions would always pass; remove \"routes\" to make a fallback ending");
				return false;
			}
			Out.Routes.Add(MoveTemp(Route));
		}
	}

	return true;
}
