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

EUOGangStatus FUOFactionRules::StatusFor(int32 Pressure)
{
	if (Pressure >= 90)
	{
		return EUOGangStatus::Broken;
	}
	if (Pressure >= 60)
	{
		return EUOGangStatus::Leaderless;
	}
	if (Pressure >= 30)
	{
		return EUOGangStatus::UnderPressure;
	}
	return EUOGangStatus::Established;
}

const TCHAR* FUOFactionRules::StatusLabel(EUOGangStatus Status)
{
	switch (Status)
	{
	case EUOGangStatus::UnderPressure: return TEXT("under pressure");
	case EUOGangStatus::Leaderless:    return TEXT("leaderless");
	case EUOGangStatus::Broken:        return TEXT("broken");
	default:                           return TEXT("established");
	}
}

bool FUOFactionRules::RivalActs(EUOGangStatus HomeStatus, bool bRivalAvailable, int32 Roll)
{
	if (!bRivalAvailable)
	{
		return false;
	}
	// A broken gang has lost its streets. A leaderless one is losing them about half the time.
	return HomeStatus == EUOGangStatus::Broken || (HomeStatus == EUOGangStatus::Leaderless && Roll == 0);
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

	FString TypeName;
	if (Root->TryGetStringField(TEXT("type"), TypeName) && !TypeName.IsEmpty())
	{
		Out.Type = FName(*TypeName.ToLower());
	}
	FString ParentName;
	if (Root->TryGetStringField(TEXT("parent"), ParentName) && !ParentName.IsEmpty())
	{
		Out.Parent = FName(*ParentName);
	}
	Out.MemberName = OrgReadText(Root, TEXT("member_name"));

	const TArray<TSharedPtr<FJsonValue>>* ColorItems = nullptr;
	if (Root->TryGetArrayField(TEXT("color"), ColorItems) && ColorItems && ColorItems->Num() >= 3)
	{
		Out.Color = FLinearColor(
			static_cast<float>((*ColorItems)[0]->AsNumber()),
			static_cast<float>((*ColorItems)[1]->AsNumber()),
			static_cast<float>((*ColorItems)[2]->AsNumber()));
	}

	const auto ReadNames = [&Root](const TCHAR* Field, TArray<FName>& OutNames, bool bLower)
	{
		const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
		if (Root->TryGetArrayField(Field, Items) && Items)
		{
			for (const TSharedPtr<FJsonValue>& Item : *Items)
			{
				const FString Value = Item.IsValid() ? Item->AsString() : FString();
				if (!Value.IsEmpty())
				{
					OutNames.Add(FName(bLower ? *Value.ToLower() : *Value));
				}
			}
		}
	};
	ReadNames(TEXT("districts"), Out.Districts, true);
	ReadNames(TEXT("rivals"), Out.Rivals, false);
	ReadNames(TEXT("partners"), Out.Partners, false);

	return UOStateRules::ParseConditions(Root, TEXT("known_when"), Out.KnownWhen, OutError);
}
