#include "SLVegetationSettings.h"

#include "SLVegetationDef.h"

FSLPlantRules USLVegetationSettings::MakeRules() const
{
	constexpr double CmPerM = 100.0;
	FSLPlantRules Rules;
	Rules.Climate = Climate;
	Rules.ForestShare01 = ForestShare01;
	Rules.ForestPatchCm = ForestPatchM * CmPerM;
	Rules.MoisturePatchCm = MoisturePatchM * CmPerM;
	Rules.MixPatchCm = MixPatchM * CmPerM;
	Rules.MaxTreesPerHa = MaxTreesPerHaCount;
	Rules.WoodyRoadGapCm = WoodyRoadGapM * CmPerM;
	Rules.GroundRoadGapCm = GroundRoadGapM * CmPerM;
	Rules.WoodyBlockGapCm = WoodyBuildingGapM * CmPerM;
	Rules.GroundBlockGapCm = GroundBuildingGapM * CmPerM;
	Rules.StreetSpacingCm = StreetSpacingM * CmPerM;
	Rules.StreetCornerGapCm = StreetCornerGapM * CmPerM;
	Rules.PlantingStripCm = PlantingStripCm;
	return Rules;
}

TArray<FSLPlantSpecies> USLVegetationSettings::MakeSpecies() const
{
	TArray<FSLPlantSpecies> Kinds;
	for (const USLVegetationDef* const Def : Species)
	{
		if (Def != nullptr)
		{
			Kinds.Add(Def->MakeSpecies(StopTrunkCm));
		}
	}
	return Kinds;
}
