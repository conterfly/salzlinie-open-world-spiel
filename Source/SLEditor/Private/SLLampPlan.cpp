#include "SLLampPlan.h"

#include "SLBuildingTypes.h"
#include "SLPlantTypes.h"
#include "SLRoadGraph.h"
#include "SLRoadPath.h"
#include "SLRoadTypes.h"

namespace
{
	/** Stelle auf der Mittellinie. */
	FSLRoadPath::FRow FindRow(const FSLRoadPath& Path, double DistanceCm)
	{
		const int32 Next = FMath::Max(Path.Rows.IndexOfByPredicate([DistanceCm](const FSLRoadPath::FRow& Row) { return Row.DistanceCm >= DistanceCm; }), 1);
		const FSLRoadPath::FRow& Low = Path.Rows[Next - 1];
		const FSLRoadPath::FRow& High = Path.Rows[Next];
		const double Share = (DistanceCm - Low.DistanceCm) / FMath::Max(High.DistanceCm - Low.DistanceCm, UE_DOUBLE_KINDA_SMALL_NUMBER);
		return { FMath::Lerp(Low.Position, High.Position, Share), FMath::Lerp(Low.Direction, High.Direction, Share).GetSafeNormal(), DistanceCm };
	}

	FTransform MakeFoot(const FVector& Place, const FVector& ToRoad)
	{
		return FTransform(FRotator(0.0, FMath::RadiansToDegrees(FMath::Atan2(ToRoad.Y, ToRoad.X)), 0.0), Place);
	}
}

TArray<FSLLampPlace> FSLLampPlan::AlongRoad(const FSLRoadPath& Path, const FSLRoadProfile& Profile, double SpacingCm, double EdgeCm)
{
	/** Kürzere Stücke zwischen zwei Kreuzungen bekommen genug Licht von dort. */
	constexpr double MinLengthShare = 0.35;
	TArray<FSLLampPlace> Places;
	const double LengthCm = Path.GetLengthCm();
	if (Profile.Kind == ESLRoadKind::Dirt || Path.Rows.Num() < 2 || LengthCm < SpacingCm * MinLengthShare)
	{
		return Places;
	}
	const bool bBothSides = Profile.Kind == ESLRoadKind::Main;
	const bool bSodium = Profile.Kind == ESLRoadKind::Highway || Profile.Kind == ESLRoadKind::Alley;
	const double OutCm = Profile.GetHalfWidthCm() + EdgeCm;
	const auto AddLamp = [&](double DistanceCm, double Side)
	{
		const FSLRoadPath::FRow Row = FindRow(Path, DistanceCm);
		const FVector Outward = Row.GetRight() * Side;
		Places.Add({ MakeFoot(Row.Position + Outward * OutCm, -Outward), bSodium });
	};
	if (Profile.Kind == ESLRoadKind::Highway)
	{
		const int32 Count = FMath::CeilToInt32(LengthCm / SpacingCm - UE_DOUBLE_KINDA_SMALL_NUMBER);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			AddLamp((Index + 0.5) * LengthCm / Count, 1.0);
			AddLamp((Index + 0.5) * LengthCm / Count, -1.0);
		}
		return Places;
	}
	// In der Stadt beginnt die Reihe gleich hinter der Kreuzung. So bekommt jede Einmündung eine Laterne, und die Kreuzung ist hell.
	constexpr double MouthGapCm = 200.0;
	const double RowCm = LengthCm - 2.0 * MouthGapCm;
	const double Shift = bBothSides ? 0.5 : 0.0;
	const int32 GapCount = FMath::Max(FMath::CeilToInt32(RowCm / SpacingCm - Shift - UE_DOUBLE_KINDA_SMALL_NUMBER), 1);
	const double StepCm = RowCm / (GapCount + Shift);
	for (int32 Index = 0; Index <= GapCount; ++Index)
	{
		AddLamp(MouthGapCm + Index * StepCm, 1.0);
		if (bBothSides)
		{
			// Von der anderen Kreuzung aus gezählt, das ergibt den Versatz um einen halben Abstand.
			AddLamp(LengthCm - MouthGapCm - Index * StepCm, -1.0);
		}
	}
	return Places;
}

void FSLLampPlan::MoveBetweenTrees(TArray<FSLLampPlace>& Places, TConstArrayView<FSLPlantCurb> Curbs, const FSLPlantRules& Rules)
{
	/** Weiter weg gehört der Mast nicht mehr zu diesem Bordstein. */
	constexpr double ReachCm = 300.0;
	/** Ab hier ragt keine Krone mehr in die Leuchte. */
	constexpr double FreeCm = 500.0;
	for (FSLLampPlace& Place : Places)
	{
		const FVector Foot = Place.Foot.GetLocation();
		const FSLPlantCurb* Nearest = nullptr;
		double NearestCm = ReachCm;
		for (const FSLPlantCurb& Curb : Curbs)
		{
			const double DistanceCm = FMath::PointDistToSegment(FVector(Foot.X, Foot.Y, Curb.Start.Z), Curb.Start, Curb.End);
			if (DistanceCm < NearestCm)
			{
				Nearest = &Curb;
				NearestCm = DistanceCm;
			}
		}
		const double CurbCm = Nearest != nullptr ? FVector::Dist2D(Nearest->Start, Nearest->End) : 0.0;
		if (Nearest == nullptr || Rules.GetStreetGapCount(CurbCm) == INDEX_NONE)
		{
			continue;
		}
		const FVector Along = (Nearest->End - Nearest->Start).GetSafeNormal2D();
		const double FootCm = (Foot - Nearest->Start) | Along;
		const double FirstCm = Rules.GetFirstStreetTreeCm(CurbCm);
		const int32 NearTree = FMath::Clamp(FMath::RoundToInt32((FootCm - FirstCm) / Rules.StreetSpacingCm), 0, Rules.GetStreetGapCount(CurbCm));
		if (FMath::Abs(FootCm - FirstCm - NearTree * Rules.StreetSpacingCm) >= FreeCm)
		{
			continue;
		}
		const double Gap = FMath::RoundToDouble((FootCm - FirstCm) / Rules.StreetSpacingCm - 0.5);
		const double NewCm = FirstCm + (Gap + 0.5) * Rules.StreetSpacingCm;
		// Vor dem ersten und hinter dem letzten Baum gibt es auch Platz, aber nicht auf der Kreuzung.
		if (NewCm >= 0.0 && NewCm <= CurbCm)
		{
			Place.Foot.SetLocation(Foot + Along * (NewCm - FootCm));
		}
	}
}

void FSLLampPlan::ClearLanes(TArray<FSLLampPlace>& Places, const FSLRoadGraph& Graph, double EdgeCm)
{
	Places.RemoveAll([&Graph, EdgeCm](const FSLLampPlace& Place)
	{
		const FVector Foot = Place.Foot.GetLocation();
		const FSLLanePlace Nearest = Graph.FindNearestLane(Foot);
		// Etwas Spielraum, weil die Spur zwischen ihren Stützstellen gerade läuft.
		constexpr double SlackShare = 0.5;
		return Nearest.Lane != INDEX_NONE
			&& FVector::Dist2D(Nearest.Position, Foot) < Graph.GetData().Lanes[Nearest.Lane].WidthCm / 2.0 + EdgeCm * SlackShare;
	});
}

TArray<FSLLampPlace> FSLLampPlan::AroundBlock(const FTransform& Center, double SpacingCm, double EdgeCm)
{
	using FStreet = FSLStreetDims;
	TArray<FSLLampPlace> Places;
	const double LengthCm = FStreet::BlockLengthCm + 2.0 * FStreet::SidewalkWidthCm;
	const double WidthCm = FStreet::BlockWidthCm + 2.0 * FStreet::SidewalkWidthCm;
	for (int32 Side = 0; Side < FSLRectSides::Count; ++Side)
	{
		// FSLRectSides rechnet ab der linken vorderen Ecke, der Block ab seiner Mitte.
		const FTransform Frame = FSLRectSides::GetFrame(Side, LengthCm, WidthCm) * FTransform(FVector(-LengthCm / 2.0, WidthCm / 2.0, 0.0));
		const double SideCm = FSLRectSides::GetLengthCm(Side, LengthCm, WidthCm);
		const int32 Count = FMath::CeilToInt32(SideCm / SpacingCm - UE_DOUBLE_KINDA_SMALL_NUMBER);
		for (int32 Index = 0; Index < Count; ++Index)
		{
			const FTransform InBlock = FTransform(FVector((Index + 0.5) * SideCm / Count, -EdgeCm, FStreet::CurbHeightCm)) * Frame;
			const FTransform InWorld = InBlock * Center;
			Places.Add({ MakeFoot(InWorld.GetLocation(), InWorld.GetRotation().RotateVector(FVector::RightVector)), /*bSodium*/ false });
		}
	}
	return Places;
}
