#include "SLPartCatalog.h"

namespace
{
	TArray<FSLPartInfo> MakeCatalog()
	{
		using FPartDims = FSLBuildingDims;
		using FRoadDims = FSLStreetDims;
		constexpr double RoofThicknessCm = 10.0;
		const FVector Panel(FPartDims::BayWidthCm, FPartDims::WallThicknessCm, FPartDims::FloorHeightCm);
		const FVector Parapet(FPartDims::BayWidthCm, FPartDims::WallThicknessCm, FPartDims::ParapetHeightCm);
		const FVector Gable(FPartDims::BayWidthCm, FPartDims::WallThicknessCm, FPartDims::RoofRiseCm);
		const FVector RoofTile(FPartDims::BayWidthCm, FPartDims::BayWidthCm, RoofThicknessCm);

		TArray<FSLPartInfo> Parts;
		for (const ESLBuildingStyle Style : FSLPartCatalog::GetStyles())
		{
			for (const TCHAR* const Variant : { TEXT("A"), TEXT("B"), TEXT("C"), TEXT("Ground"), TEXT("Shop") })
			{
				Parts.Add({ FSLPartCatalog::MakeName(TEXT("Window"), Style, Variant), ESLPartKind::Panel, Panel });
			}
			for (const TCHAR* const Variant : { TEXT("Main"), TEXT("Shop") })
			{
				Parts.Add({ FSLPartCatalog::MakeName(TEXT("Door"), Style, Variant), ESLPartKind::Panel, Panel });
			}
			for (const TCHAR* const Variant : { TEXT("Floor"), TEXT("FloorCorner"), TEXT("Top"), TEXT("TopCorner") })
			{
				Parts.Add({ FSLPartCatalog::MakeName(TEXT("Cornice"), Style, Variant), ESLPartKind::Detail });
			}
		}

		Parts.Add({ TEXT("Wall_Ground"), ESLPartKind::Panel, Panel });
		Parts.Add({ TEXT("Wall_Blank"), ESLPartKind::Panel, Panel });
		Parts.Add({ TEXT("Door_Yard"), ESLPartKind::Panel, Panel });
		// Am Anfang und Ende einer Seite auf Gehrung, sonst lägen an den Ecken zwei Flächen aufeinander.
		Parts.Add({ TEXT("Parapet"), ESLPartKind::Panel, Parapet });
		Parts.Add({ TEXT("Parapet_Start"), ESLPartKind::Panel, Parapet });
		Parts.Add({ TEXT("Parapet_End"), ESLPartKind::Panel, Parapet });
		// Gespiegelte Teile sind eigene Meshes, negative Skalierung würde die Normalen umdrehen.
		Parts.Add({ TEXT("Wall_GableFill"), ESLPartKind::Gable, Gable });
		Parts.Add({ TEXT("Wall_GableRise"), ESLPartKind::Gable, Gable });
		Parts.Add({ TEXT("Wall_GableFall"), ESLPartKind::Gable, Gable });
		Parts.Add({ TEXT("Roof_Flat"), ESLPartKind::Roof, RoofTile });
		Parts.Add({ TEXT("Roof_Slope"), ESLPartKind::Roof, RoofTile });
		for (const TCHAR* const Name : { TEXT("Roof_Eaves"), TEXT("Roof_Ridge"), TEXT("Chimney"), TEXT("RoofVent"), TEXT("Downpipe"), TEXT("Awning"), TEXT("Sign") })
		{
			Parts.Add({ Name, ESLPartKind::Detail });
		}

		const FVector Sidewalk(FRoadDims::SidewalkLengthCm, FRoadDims::SidewalkWidthCm, FRoadDims::CurbHeightCm);
		const double OuterCornerCm = FRoadDims::SidewalkWidthCm + FRoadDims::OuterCornerArmCm;
		Parts.Add({ TEXT("Curb"), ESLPartKind::Street, FVector(FRoadDims::SidewalkLengthCm, FRoadDims::CurbWidthCm, FRoadDims::CurbHeightCm) });
		Parts.Add({ TEXT("Curb_Corner"), ESLPartKind::Street, Sidewalk });
		Parts.Add({ TEXT("Sidewalk"), ESLPartKind::Street, Sidewalk - FVector(0.0, FRoadDims::CurbWidthCm, 0.0) });
		Parts.Add({ TEXT("Sidewalk_Corner"), ESLPartKind::Street, Sidewalk });
		Parts.Add({ TEXT("Sidewalk_OuterCorner"), ESLPartKind::Street, FVector(OuterCornerCm, OuterCornerCm, FRoadDims::CurbHeightCm) });
		Parts.Add({ TEXT("Sidewalk_Lowered"), ESLPartKind::Street, FVector(Sidewalk.X, Sidewalk.Y, FRoadDims::LoweredCurbHeightCm) });
		Parts.Add({ TEXT("Sidewalk_RampDown"), ESLPartKind::Street, Sidewalk });
		Parts.Add({ TEXT("Sidewalk_RampUp"), ESLPartKind::Street, Sidewalk });
		Parts.Add({ TEXT("Road_Straight"), ESLPartKind::Street, FVector(FRoadDims::RoadLengthCm, FRoadDims::RoadWidthCm, 0.0) });
		Parts.Add({ TEXT("Road_Corner"), ESLPartKind::Street, FVector(FRoadDims::RoadWidthCm + FRoadDims::SidewalkWidthCm, FRoadDims::RoadWidthCm + FRoadDims::SidewalkWidthCm, 0.0) });
		Parts.Add({ TEXT("Yard"), ESLPartKind::Street, FVector(FRoadDims::YardTileCm, FRoadDims::YardTileCm, FRoadDims::CurbHeightCm) });
		return Parts;
	}
}

FBox FSLPartInfo::GetBox() const
{
	double BottomCm = 0.0;
	double TopCm = SizeCm.Z;
	if (Kind == ESLPartKind::Street)
	{
		BottomCm = -FSLBuildingDims::FootingCm;
	}
	else if (Kind == ESLPartKind::Roof)
	{
		BottomCm = -SizeCm.Z;
		TopCm = 0.0;
	}
	return FBox(FVector(0.0, -SizeCm.Y, BottomCm), FVector(SizeCm.X, 0.0, TopCm));
}

const TArray<FSLPartInfo>& FSLPartCatalog::GetAll()
{
	static const TArray<FSLPartInfo> Parts = MakeCatalog();
	return Parts;
}

const FSLPartInfo* FSLPartCatalog::Find(FName Name)
{
	return GetAll().FindByPredicate([Name](const FSLPartInfo& Part) { return Part.Name == Name; });
}

FName FSLPartCatalog::MakeName(const TCHAR* Group, ESLBuildingStyle Style, const TCHAR* Variant)
{
	return FName(*FString::Printf(TEXT("%s_%s_%s"), Group, GetStyleName(Style), Variant));
}

const TCHAR* FSLPartCatalog::GetStyleName(ESLBuildingStyle Style)
{
	switch (Style)
	{
	case ESLBuildingStyle::Plaster:
		return TEXT("Plaster");
	case ESLBuildingStyle::Concrete:
		return TEXT("Concrete");
	default:
		return TEXT("Brick");
	}
}

TConstArrayView<ESLBuildingStyle> FSLPartCatalog::GetStyles()
{
	static const TArray<ESLBuildingStyle> Styles = { ESLBuildingStyle::Brick, ESLBuildingStyle::Plaster, ESLBuildingStyle::Concrete };
	return Styles;
}

FName FSLPartCatalog::GetMaterialName(FName Slot, ESLBuildingStyle Style)
{
	const bool bStyled = Slot == TEXT("Ground") || Slot == TEXT("Wall") || Slot == TEXT("Trim");
	return bStyled ? FName(*FString::Printf(TEXT("%s_%s"), GetStyleName(Style), *Slot.ToString())) : Slot;
}
