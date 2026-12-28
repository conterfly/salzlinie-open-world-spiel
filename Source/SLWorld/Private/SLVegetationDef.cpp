#include "SLVegetationDef.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

FSLPlantSpecies USLVegetationDef::MakeSpecies(double StopTrunkCm) const
{
	FSLPlantSpecies Kind;
	Kind.Layer = Layer;
	switch (Layer)
	{
	case ESLPlantLayer::Bush:
		Kind.Group = ESLPlantGroup::Bush;
		break;
	case ESLPlantLayer::Grass:
		Kind.Group = ESLPlantGroup::Grass;
		break;
	case ESLPlantLayer::Cover:
		Kind.Group = ESLPlantGroup::Cover;
		break;
	default:
		Kind.Group = StopsVehicles(StopTrunkCm) ? ESLPlantGroup::Tree : ESLPlantGroup::ThinTree;
		break;
	}
	Kind.ForestPerHa = ForestPerHaCount;
	Kind.MeadowPerHa = MeadowPerHaCount;
	Kind.StreetShare = StreetShareFactor;
	Kind.MaxSlopeDeg = MaxSlopeDeg;
	Kind.MinHeightCm = MinHeightM * 100.0;
	Kind.MaxHeightCm = MaxHeightM * 100.0;
	Kind.MinMoisture01 = MinMoisture01;
	Kind.MaxMoisture01 = MaxMoisture01;
	Kind.MinScale = MinScaleFactor;
	Kind.MaxScale = MaxScaleFactor;
	Kind.TrunkCm = TrunkCm;
	Kind.ClimateMask = 0;
	for (const ESLPlantClimate Climate : Climates)
	{
		Kind.ClimateMask |= 1u << static_cast<uint32>(Climate);
	}
	const auto AddVariants = [&Kind](const TArray<TSoftObjectPtr<UStaticMesh>>& Meshes, ESLPlantHabit Habit)
	{
		for (const TSoftObjectPtr<UStaticMesh>& Mesh : Meshes)
		{
			Kind.Variants.Add({ Mesh.ToSoftObjectPath(), Habit });
		}
	};
	AddVariants(OpenMeshes, ESLPlantHabit::Open);
	AddVariants(ForestMeshes, ESLPlantHabit::Forest);
	AddVariants(StreetMeshes, ESLPlantHabit::Street);
	return Kind;
}

const TArray<TSoftObjectPtr<UStaticMesh>>& USLVegetationDef::GetMeshes(ESLPlantHabit Habit) const
{
	const TArray<TSoftObjectPtr<UStaticMesh>>& Own = Habit == ESLPlantHabit::Forest ? ForestMeshes : Habit == ESLPlantHabit::Street ? StreetMeshes : OpenMeshes;
	return Own.IsEmpty() ? OpenMeshes : Own;
}

int32 FSLPlantSpecies::ChooseVariant(ESLPlantHabit Habit, double Chance) const
{
	const auto Count = [this](ESLPlantHabit Wanted)
	{
		int32 Found = 0;
		for (const FSLPlantVariant& Variant : Variants)
		{
			Found += Variant.Habit == Wanted ? 1 : 0;
		}
		return Found;
	};
	int32 FittingCount = Count(Habit);
	if (FittingCount == 0)
	{
		Habit = ESLPlantHabit::Open;
		FittingCount = Count(Habit);
	}
	int32 Rest = FMath::Min(FMath::FloorToInt32(Chance * FittingCount), FittingCount - 1);
	for (int32 Index = 0; Index < Variants.Num() && Rest >= 0; ++Index)
	{
		if (Variants[Index].Habit == Habit && Rest-- == 0)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

#if WITH_EDITOR
EDataValidationResult USLVegetationDef::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	const auto Check = [&Context, &Result](bool bOk, const TCHAR* Problem)
	{
		if (!bOk)
		{
			Context.AddError(FText::FromString(Problem));
			Result = EDataValidationResult::Invalid;
		}
	};
	Check(MinHeightM < MaxHeightM, TEXT("MinHeightM muss kleiner sein als MaxHeightM"));
	Check(MinMoisture01 < MaxMoisture01, TEXT("MinMoisture01 muss kleiner sein als MaxMoisture01"));
	Check(MinScaleFactor <= MaxScaleFactor, TEXT("MinScaleFactor darf nicht groesser sein als MaxScaleFactor"));
	Check((Layer == ESLPlantLayer::Tree) == (TrunkCm > 0.0f), TEXT("TrunkCm: Baeume brauchen einen Stamm, alles andere hat keinen"));
	Check(Layer == ESLPlantLayer::Tree || StreetShareFactor == 0.0f, TEXT("StreetShareFactor: Nur Baeume stehen an der Strasse"));
	Check(!Climates.Contains(ESLPlantClimate::Count), TEXT("Climates: Count ist kein Klima"));
	Check((Sap.Kind == ESLSapKind::None) == (Sap.CutMl <= 0.0f), TEXT("Sap: Wer Saft hat, braucht CutMl, ohne Saft ist es 0"));
	Check(Sap.Kind != ESLSapKind::None || Sap.TapPerDayL <= 0.0f, TEXT("Sap: Ohne Saft laesst sich nichts anzapfen"));
	Check(ForestPerHaCount > 0.0f || MeadowPerHaCount > 0.0f || StreetShareFactor > 0.0f, TEXT("Die Art waechst nirgends: Wald, Wiese und Strasse sind 0"));
	return Result;
}
#endif
