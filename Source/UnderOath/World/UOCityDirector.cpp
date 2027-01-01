#include "World/UOCityDirector.h"
#include "Engine/World.h"

bool FUOCityPacing::MayStart(bool bAnotherActive, float SecondsSinceLast, bool bRequested)
{
	if (bAnotherActive)
	{
		return false;
	}
	return bRequested || SecondsSinceLast >= QuietGap();
}

bool UUOCityDirector::MayStart(FName Kind, bool bRequested) const
{
	const UWorld* World = GetWorld();
	const double Now = World ? World->GetTimeSeconds() : 0.0;
	return FUOCityPacing::MayStart(!Holder.IsNone(), static_cast<float>(Now - FreeSince), bRequested);
}

void UUOCityDirector::Claim(FName Kind)
{
	Holder = Kind;
}

void UUOCityDirector::Release(FName Kind)
{
	if (Holder == Kind)
	{
		Holder = NAME_None;
		const UWorld* World = GetWorld();
		FreeSince = World ? World->GetTimeSeconds() : 0.0;
	}
}
