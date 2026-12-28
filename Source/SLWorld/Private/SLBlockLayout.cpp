#include "SLBlockLayout.h"

#include "SLBuildingDef.h"

namespace
{
	using FStreet = FSLStreetDims;

	/** Teile der Ausfahrt in der Mitte einer kurzen Seite, beim Blick vom Block zur Straße von rechts nach links. */
	constexpr int32 DrivewayPartCount = 4;

	/** Rechteck um den Block, auf jeder Seite um GrowCm größer. */
	class FRing
	{
	public:
		explicit FRing(double InGrowCm) : GrowCm(InGrowCm) {}

		double GetLengthCm(int32 Side) const { return FSLRectSides::GetLengthCm(Side, FStreet::BlockLengthCm, FStreet::BlockWidthCm) + 2.0 * GrowCm; }

		/** Koordinaten einer Seite. X läuft an ihr entlang, Y zeigt vom Block weg. */
		FTransform GetFrame(int32 Side) const
		{
			const double LengthCm = FStreet::BlockLengthCm + 2.0 * GrowCm;
			const double WidthCm = FStreet::BlockWidthCm + 2.0 * GrowCm;
			return FSLRectSides::GetFrame(Side, LengthCm, WidthCm) * FTransform(FVector(-LengthCm / 2.0, WidthCm / 2.0, 0.0));
		}

	private:
		double GrowCm;
	};

	void Add(TArray<FSLPlacedPart>& Parts, const FTransform& Frame, FName Part, double AlongCm, double InsideCm = 0.0)
	{
		FSLPlacedPart& Placed = Parts.AddDefaulted_GetRef();
		Placed.Part = Part;
		Placed.Transform = FTransform(FVector(AlongCm, -InsideCm, 0.0)) * Frame;
		Placed.UvOffsetM = FVector2f(FVector2D(AlongCm, -InsideCm) / 100.0);
	}

	void AddYard(TArray<FSLPlacedPart>& Parts)
	{
		const FTransform Frame = FRing(-FStreet::BuildingDepthCm).GetFrame(0);
		const int32 ColumnCount = FMath::RoundToInt32((FStreet::BlockLengthCm - 2.0 * FStreet::BuildingDepthCm) / FStreet::YardTileCm);
		const int32 RowCount = FMath::RoundToInt32((FStreet::BlockWidthCm - 2.0 * FStreet::BuildingDepthCm) / FStreet::YardTileCm);
		for (int32 Column = 0; Column < ColumnCount; ++Column)
		{
			for (int32 Row = 0; Row < RowCount; ++Row)
			{
				Add(Parts, Frame, TEXT("Yard"), Column * FStreet::YardTileCm, Row * FStreet::YardTileCm);
			}
		}
	}

	/** Gehweg am Block. Bezug ist die Kante zur Fahrbahn. */
	void AddInnerSidewalk(TArray<FSLPlacedPart>& Parts, int32 Side)
	{
		const FRing Ring(FStreet::SidewalkWidthCm);
		const FTransform Frame = Ring.GetFrame(Side);
		Add(Parts, Frame, TEXT("Sidewalk_Corner"), 0.0);
		Add(Parts, Frame, TEXT("Curb_Corner"), 0.0);
		const int32 Count = FMath::RoundToInt32((Ring.GetLengthCm(Side) - 2.0 * FStreet::SidewalkWidthCm) / FStreet::SidewalkLengthCm);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double AlongCm = FStreet::SidewalkWidthCm + Index * FStreet::SidewalkLengthCm;
			Add(Parts, Frame, TEXT("Curb"), AlongCm);
			Add(Parts, Frame, TEXT("Sidewalk"), AlongCm, FStreet::CurbWidthCm);
		}
	}

	void AddRoad(TArray<FSLPlacedPart>& Parts, int32 Side)
	{
		const FRing Ring(FStreet::SidewalkWidthCm + FStreet::RoadWidthCm);
		const FTransform Frame = Ring.GetFrame(Side);
		Add(Parts, Frame, TEXT("Road_Corner"), 0.0);
		const int32 Count = FMath::RoundToInt32((Ring.GetLengthCm(Side) - 2.0 * FStreet::RoadWidthCm) / FStreet::RoadLengthCm);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			Add(Parts, Frame, TEXT("Road_Straight"), FStreet::RoadWidthCm + Index * FStreet::RoadLengthCm);
		}
	}

	/** Gehweg auf der anderen Straßenseite. */
	void AddOuterSidewalk(TArray<FSLPlacedPart>& Parts, int32 Side)
	{
		const FRing CornerRing(2.0 * FStreet::SidewalkWidthCm + FStreet::RoadWidthCm);
		Add(Parts, CornerRing.GetFrame(Side), TEXT("Sidewalk_OuterCorner"), 0.0);

		// Die Bordsteinkante zeigt zum Block, deshalb laufen die Teile hier andersherum.
		const FRing Ring(FStreet::SidewalkWidthCm + FStreet::RoadWidthCm);
		const FTransform Turned = FTransform(FRotator(0.0, 180.0, 0.0), FVector(Ring.GetLengthCm(Side), 0.0, 0.0)) * Ring.GetFrame(Side);
		const int32 Count = FMath::RoundToInt32((Ring.GetLengthCm(Side) - 2.0 * FStreet::OuterCornerArmCm) / FStreet::SidewalkLengthCm);
		const int32 FirstDrivewayPart = Side % 2 != 0 ? (Count - DrivewayPartCount) / 2 : INDEX_NONE;
		static const TCHAR* const DrivewayParts[DrivewayPartCount] = { TEXT("Sidewalk_RampDown"), TEXT("Sidewalk_Lowered"), TEXT("Sidewalk_Lowered"), TEXT("Sidewalk_RampUp") };
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const double AlongCm = FStreet::OuterCornerArmCm + Index * FStreet::SidewalkLengthCm;
			const int32 DrivewayPart = Index - FirstDrivewayPart;
			if (FirstDrivewayPart != INDEX_NONE && DrivewayPart >= 0 && DrivewayPart < DrivewayPartCount)
			{
				Add(Parts, Turned, DrivewayParts[DrivewayPart], AlongCm);
				continue;
			}
			Add(Parts, Turned, TEXT("Curb"), AlongCm);
			Add(Parts, Turned, TEXT("Sidewalk"), AlongCm, FStreet::CurbWidthCm);
		}
	}
}

TArray<FSLPlacedPart> FSLBlockLayout::BuildStreet(bool bWithRoad)
{
	TArray<FSLPlacedPart> Parts;
	AddYard(Parts);
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		AddInnerSidewalk(Parts, Side);
		if (bWithRoad)
		{
			AddRoad(Parts, Side);
			AddOuterSidewalk(Parts, Side);
		}
	}
	return Parts;
}

bool FSLBlockLayout::PlaceBuildings(TConstArrayView<const USLBuildingDef*> Buildings, TArray<FTransform>& OutPlaces, FString& OutProblem)
{
	OutPlaces.Reset();
	const FRing Ring(0.0);
	int32 Next = 0;
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		// Die Eckhäuser stehen an den langen Seiten, die kurzen beginnen dahinter.
		const double StartCm = Side % 2 == 0 ? 0.0 : FStreet::BuildingDepthCm;
		const double EndCm = Ring.GetLengthCm(Side) - StartCm;
		double AlongCm = StartCm;
		while (AlongCm < EndCm && Buildings.IsValidIndex(Next))
		{
			const USLBuildingDef* const Building = Buildings[Next];
			if (Building == nullptr || Building->GetDepthCm() != FStreet::BuildingDepthCm)
			{
				OutProblem = FString::Printf(TEXT("%s fehlt oder ist nicht %.0f m tief"), *GetNameSafe(Building), FStreet::BuildingDepthCm / 100.0);
				return false;
			}
			OutPlaces.Add(FTransform(FVector(AlongCm, 0.0, FStreet::CurbHeightCm)) * Ring.GetFrame(Side));
			AlongCm += Building->GetWidthCm();
			++Next;
		}
		if (AlongCm != EndCm)
		{
			OutProblem = FString::Printf(TEXT("Seite %d ist %.0f m lang, die Gebaeude reichen %.0f m weit"), Side, (EndCm - StartCm) / 100.0, (AlongCm - StartCm) / 100.0);
			return false;
		}
	}
	if (Next != Buildings.Num())
	{
		OutProblem = FString::Printf(TEXT("Der Block fasst nur %d von %d Gebaeuden"), Next, Buildings.Num());
		return false;
	}
	return true;
}
