#include "Missions/UOMissionTypes.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	FString MissionReadString(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		FString Text;
		if (Json.IsValid())
		{
			Json->TryGetStringField(Field, Text);
		}
		return Text;
	}

	int32 MissionReadInt(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field, int32 Default)
	{
		double Number = 0.0;
		if (Json.IsValid() && Json->TryGetNumberField(Field, Number))
		{
			return FMath::RoundToInt32(Number);
		}
		return Default;
	}

	bool MissionReadBool(const TSharedPtr<FJsonObject>& Json, const TCHAR* Field)
	{
		bool bValue = false;
		if (Json.IsValid())
		{
			Json->TryGetBoolField(Field, bValue);
		}
		return bValue;
	}
}

bool FUOObjectiveDef::IsComplete(const FUOPersistentState& State) const
{
	return FUOStateCondition::AllPass(Complete, State);
}

bool FUOMissionDef::IsAvailable(const FUOPersistentState& State) const
{
	return !State.IsMissionComplete(Id) && FUOStateCondition::AllPass(Requires, State);
}

bool FUOMissionDef::AreRequiredObjectivesComplete(const FUOPersistentState& State) const
{
	bool bAnyRequired = false;
	for (const FUOObjectiveDef& Objective : Objectives)
	{
		if (Objective.bOptional)
		{
			continue;
		}
		bAnyRequired = true;
		if (!Objective.IsComplete(State))
		{
			return false;
		}
	}
	return bAnyRequired;
}

FString FUOMissionDef::GradeFor(int32 Earned, int32 Total)
{
	if (Total <= 0)
	{
		return TEXT("A");
	}
	const int32 Percent = (Earned * 100) / Total;
	if (Percent >= 95) { return TEXT("S"); }
	if (Percent >= 85) { return TEXT("A"); }
	if (Percent >= 70) { return TEXT("B"); }
	if (Percent >= 55) { return TEXT("C"); }
	if (Percent >= 40) { return TEXT("D"); }
	return TEXT("F");
}

FUOMissionScore FUOMissionDef::Score(const FUOPersistentState& State) const
{
	FUOMissionScore Result;
	for (const FUORatingLineDef& Line : Rating)
	{
		const bool bPasses = FUOStateCondition::AllPass(Line.Conditions, State);
		if (Line.bConduct)
		{
			if (bPasses)
			{
				Result.ConductFlags.Add(Line.Label);
			}
			continue;
		}

		Result.Total += Line.Points;
		if (bPasses)
		{
			Result.Earned += Line.Points;
		}
		Result.PerformanceEarned.Add(bPasses);
	}
	Result.Grade = GradeFor(Result.Earned, Result.Total);
	return Result;
}

bool FUOMissionDef::ParseJson(const FString& JsonText, FUOMissionDef& Out, FString& OutError)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<TCHAR>> Reader = TJsonReaderFactory<TCHAR>::Create(JsonText);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = FString::Printf(TEXT("not valid JSON (%s)"), *Reader->GetErrorMessage());
		return false;
	}

	Out = FUOMissionDef();

	const FString MissionId = MissionReadString(Root, TEXT("id"));
	const FString Title = MissionReadString(Root, TEXT("title"));
	if (MissionId.IsEmpty() || Title.IsEmpty())
	{
		OutError = TEXT("a mission needs \"id\" and \"title\"");
		return false;
	}

	Out.Id = FName(*MissionId);
	Out.Title = FText::FromString(Title);
	Out.Briefing = FText::FromString(MissionReadString(Root, TEXT("briefing")));
	Out.Chapter = MissionReadInt(Root, TEXT("chapter"), 1);
	Out.Order = MissionReadInt(Root, TEXT("order"), 0);

	if (!UOStateRules::ParseConditions(Root, TEXT("requires"), Out.Requires, OutError)
		|| !UOStateRules::ParseEffects(Root, TEXT("on_complete"), Out.OnComplete, OutError)
		|| !UOStateRules::ParseEffects(Root, TEXT("skip_effects"), Out.SkipEffects, OutError))
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* ObjectiveItems = nullptr;
	if (!Root->TryGetArrayField(TEXT("objectives"), ObjectiveItems) || !ObjectiveItems || ObjectiveItems->Num() == 0)
	{
		OutError = TEXT("a mission needs a non-empty \"objectives\" array");
		return false;
	}

	for (const TSharedPtr<FJsonValue>& Item : *ObjectiveItems)
	{
		const TSharedPtr<FJsonObject> ItemJson = UOStateRules::AsObject(Item);
		const FString ObjectiveId = MissionReadString(ItemJson, TEXT("id"));
		const FString ObjectiveText = MissionReadString(ItemJson, TEXT("text"));
		if (ObjectiveId.IsEmpty() || ObjectiveText.IsEmpty())
		{
			OutError = TEXT("every objective needs \"id\" and \"text\"");
			return false;
		}

		FUOObjectiveDef Objective;
		Objective.Id = FName(*ObjectiveId);
		Objective.Text = FText::FromString(ObjectiveText);
		Objective.bOptional = MissionReadBool(ItemJson, TEXT("optional"));

		FString RuleError;
		if (!UOStateRules::ParseConditions(ItemJson, TEXT("complete"), Objective.Complete, RuleError))
		{
			OutError = FString::Printf(TEXT("objective \"%s\": %s"), *ObjectiveId, *RuleError);
			return false;
		}
		if (Objective.Complete.Num() == 0)
		{
			OutError = FString::Printf(TEXT("objective \"%s\" needs at least one condition in \"complete\""), *ObjectiveId);
			return false;
		}
		Out.Objectives.Add(MoveTemp(Objective));
	}

	const TArray<TSharedPtr<FJsonValue>>* RatingItems = nullptr;
	if (Root->TryGetArrayField(TEXT("rating"), RatingItems) && RatingItems)
	{
		for (const TSharedPtr<FJsonValue>& Item : *RatingItems)
		{
			const TSharedPtr<FJsonObject> ItemJson = UOStateRules::AsObject(Item);
			const FString Label = MissionReadString(ItemJson, TEXT("label"));
			if (Label.IsEmpty())
			{
				OutError = TEXT("every rating line needs a \"label\"");
				return false;
			}

			FUORatingLineDef Line;
			Line.Label = FText::FromString(Label);
			Line.Points = MissionReadInt(ItemJson, TEXT("points"), 0);
			Line.bConduct = MissionReadBool(ItemJson, TEXT("conduct"));

			FString RuleError;
			if (!UOStateRules::ParseConditions(ItemJson, TEXT("conditions"), Line.Conditions, RuleError))
			{
				OutError = FString::Printf(TEXT("rating line \"%s\": %s"), *Label, *RuleError);
				return false;
			}
			Out.Rating.Add(MoveTemp(Line));
		}
	}

	return true;
}
