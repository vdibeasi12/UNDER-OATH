#include "World/UOPlaceholderMaterial.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "UnderOath.h"

namespace
{
	struct FPlaceholderTintSource
	{
		bool bResolved = false;
		TWeakObjectPtr<UMaterialInterface> Material;
		FName ParameterName;
	};

	FPlaceholderTintSource& GetPlaceholderTintSource()
	{
		static FPlaceholderTintSource Source;
		return Source;
	}

	/** Picks the parameter most likely to be the base colour. */
	FName ChooseTintParameter(const TArray<FMaterialParameterInfo>& Parameters)
	{
		static const TCHAR* Preferred[] = { TEXT("Color"), TEXT("BaseColor"), TEXT("Base Color"), TEXT("Colour"), TEXT("Tint"), TEXT("DiffuseColor") };
		for (const TCHAR* Name : Preferred)
		{
			for (const FMaterialParameterInfo& Info : Parameters)
			{
				if (Info.Name.ToString().Equals(Name, ESearchCase::IgnoreCase))
				{
					return Info.Name;
				}
			}
		}
		for (const FMaterialParameterInfo& Info : Parameters)
		{
			if (Info.Name.ToString().Contains(TEXT("Color"), ESearchCase::IgnoreCase))
			{
				return Info.Name;
			}
		}
		return NAME_None;
	}

	void ResolvePlaceholderTintSource()
	{
		FPlaceholderTintSource& Source = GetPlaceholderTintSource();
		Source.bResolved = true;

		static const TCHAR* Candidates[] =
		{
			TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"),
			TEXT("/Engine/EngineDebugMaterials/DebugMeshMaterial.DebugMeshMaterial"),
			TEXT("/Engine/EngineMaterials/DefaultTextMaterialOpaque.DefaultTextMaterialOpaque"),
			TEXT("/Engine/EngineMaterials/EmissiveMeshMaterial.EmissiveMeshMaterial"),
			TEXT("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")
		};

		for (const TCHAR* Path : Candidates)
		{
			UMaterialInterface* Candidate = LoadObject<UMaterialInterface>(nullptr, Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (!Candidate)
			{
				UE_LOG(LogUnderOath, Log, TEXT("Placeholder tint: %s not found."), Path);
				continue;
			}

			TArray<FMaterialParameterInfo> Parameters;
			TArray<FGuid> ParameterIds;
			Candidate->GetAllVectorParameterInfo(Parameters, ParameterIds);

			FString Names;
			for (const FMaterialParameterInfo& Info : Parameters)
			{
				Names += Info.Name.ToString() + TEXT(" ");
			}
			UE_LOG(LogUnderOath, Log, TEXT("Placeholder tint: %s has vector parameters: [ %s]"), Path, *Names);

			const FName Chosen = ChooseTintParameter(Parameters);
			if (!Chosen.IsNone())
			{
				// Rooted so it survives garbage collection for the whole run.
				Candidate->AddToRoot();
				Source.Material = Candidate;
				Source.ParameterName = Chosen;
				UE_LOG(LogUnderOath, Log, TEXT("Placeholder tint: using %s, parameter \"%s\"."), Path, *Chosen.ToString());
				return;
			}
		}

		UE_LOG(LogUnderOath, Warning, TEXT("Placeholder tint: no engine material with a colour parameter was found. Shapes stay untinted."));
	}
}

void UOPlaceholderMaterial::Tint(UStaticMeshComponent* Component, const FLinearColor& Color)
{
	if (!Component || !Component->GetStaticMesh())
	{
		return;
	}

	FPlaceholderTintSource& Source = GetPlaceholderTintSource();
	if (!Source.bResolved)
	{
		ResolvePlaceholderTintSource();
	}
	if (!Source.Material.IsValid())
	{
		return;
	}

	UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Source.Material.Get(), Component);
	if (Instance)
	{
		Instance->SetVectorParameterValue(Source.ParameterName, Color);
		Component->SetMaterial(0, Instance);
	}
}
