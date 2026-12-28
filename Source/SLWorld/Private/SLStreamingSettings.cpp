#include "SLStreamingSettings.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	FSLStreamingGrid MakeGrid(const TCHAR* Name, double CellM, double RangeM, double MaxSizeM, bool bHasDistanceModel)
	{
		FSLStreamingGrid Grid;
		Grid.Name = Name;
		Grid.CellSizeCm = FMath::RoundToInt32(CellM * 100.0);
		Grid.LoadingRangeCm = FMath::RoundToInt32(RangeM * 100.0);
		Grid.MaxActorSizeCm = FMath::RoundToInt32(MaxSizeM * 100.0);
		Grid.bHasDistanceModel = bHasDistanceModel;
		return Grid;
	}

	FSLDistanceModel MakeDistanceModel(const TCHAR* LayerName, double CellM, double RangeM)
	{
		FSLDistanceModel Model;
		Model.LayerName = LayerName;
		Model.CellSizeCm = FMath::RoundToInt32(CellM * 100.0);
		Model.LoadingRangeCm = FMath::RoundToInt32(RangeM * 100.0);
		return Model;
	}
}

USLStreamingSettings::USLStreamingSettings()
{
	// Zellen und Entfernungen aus Modul 010. Die Höchstgrößen halten einen Actor beim Auftauchen unter etwa 2,5 Grad im Bild.
	Grids.Add(MakeGrid(TEXT("Large"), 256.0, 1500.0, 256.0, /*bHasDistanceModel*/ true));
	Grids.Add(MakeGrid(TEXT("Medium"), 128.0, 600.0, 26.0, /*bHasDistanceModel*/ true));
	Grids.Add(MakeGrid(TEXT("Small"), 64.0, 250.0, 10.0, /*bHasDistanceModel*/ false));
	Grids.Add(MakeGrid(TEXT("Interior"), 32.0, 60.0, 16.0, /*bHasDistanceModel*/ false));
	InteriorGridName = TEXT("Interior");

	DistanceModels.Add(MakeDistanceModel(TEXT("HL_Instanced"), 512.0, 3000.0));
	DistanceModels.Add(MakeDistanceModel(TEXT("HL_Merged"), 1024.0, 6000.0));
	DistanceModels.Add(MakeDistanceModel(TEXT("HL_Approx"), 2048.0, 12000.0));
}

const FSLStreamingGrid& USLStreamingSettings::FindGridForSize(double SizeCm) const
{
	check(!Grids.IsEmpty());
	const FSLStreamingGrid* Best = &Grids[0];
	for (const FSLStreamingGrid& Grid : Grids)
	{
		if (Grid.Name != InteriorGridName && SizeCm <= Grid.MaxActorSizeCm && Grid.CellSizeCm < Best->CellSizeCm)
		{
			Best = &Grid;
		}
	}
	return *Best;
}

const FSLStreamingGrid* USLStreamingSettings::FindGrid(FName Name) const
{
	return Grids.FindByPredicate([Name](const FSLStreamingGrid& Grid) { return Grid.Name == Name; });
}

#if WITH_EDITOR
EDataValidationResult USLStreamingSettings::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};

	TSet<FName> Names;
	int32 MinRangeCm = MAX_int32;
	int32 MaxRangeCm = 0;
	for (int32 Index = 0; Index < Grids.Num(); ++Index)
	{
		const FSLStreamingGrid& Grid = Grids[Index];
		bool bKnown = false;
		Names.Add(Grid.Name, &bKnown);
		if (bKnown)
		{
			AddProblem(FString::Printf(TEXT("Grids: %s kommt zweimal vor"), *Grid.Name.ToString()));
		}
		if (Index > 0 && Grid.CellSizeCm >= Grids[Index - 1].CellSizeCm)
		{
			AddProblem(FString::Printf(TEXT("Grids: %s muss feiner sein als das Raster davor"), *Grid.Name.ToString()));
		}
		MinRangeCm = FMath::Min(MinRangeCm, Grid.LoadingRangeCm);
		MaxRangeCm = FMath::Max(MaxRangeCm, Grid.LoadingRangeCm);
	}
	if (FindGrid(InteriorGridName) == nullptr || Grids[0].Name == InteriorGridName)
	{
		AddProblem(TEXT("InteriorGridName muss in Grids stehen, aber nicht an erster Stelle"));
	}
	if (StepM * 100.0 > 2.0 * MinRangeCm)
	{
		AddProblem(TEXT("StepM ist mehr als das Doppelte der kleinsten Ladeentfernung, die Ladekreise haben Luecken"));
	}
	for (const FSLDistanceModel& Model : DistanceModels)
	{
		if (Model.LoadingRangeCm <= MaxRangeCm)
		{
			AddProblem(FString::Printf(TEXT("DistanceModels: %s muss weiter reichen als die Stufe davor"), *Model.LayerName.ToString()));
		}
		MaxRangeCm = FMath::Max(MaxRangeCm, Model.LoadingRangeCm);
	}
	return Result;
}
#endif
