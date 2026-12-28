#include "SLPlantClearings.h"

#include "SLRoadGraph.h"

namespace
{
	/** Höhe einer Brücke über dem Boden, an der ein zweites Mal gesucht wird. */
	constexpr double BridgeHeightCm = 600.0;

	/** Breiteste Straße von der Mitte der äußeren Spur bis zu ihrem Rand, für die Vorauswahl. */
	constexpr double MaxRoadHalfCm = 1500.0;

	/** So stark kann sich die Höhe in einem Kartenstück ändern. */
	constexpr double MaxHeightStepCm = 5000.0;
}

double FSLPlantClearings::FBlock::GetDistCm(const FVector2D& Place) const
{
	const FVector2D Offset = Place - Center;
	const FVector2D Outside(
		FMath::Max(FMath::Abs(Offset | AxisX) - HalfSize.X, 0.0),
		FMath::Max(FMath::Abs(Offset | FVector2D(-AxisX.Y, AxisX.X)) - HalfSize.Y, 0.0));
	return Outside.Size();
}

void FSLPlantClearings::AddBlock(const FTransform& Frame, const FBox& Local)
{
	if (!Local.IsValid)
	{
		return;
	}
	const FVector Scale = Frame.GetScale3D().GetAbs();
	const FVector AxisX = Frame.GetRotation().GetAxisX();
	const FVector Extent = Local.GetExtent() * Scale;
	FBlock& Block = Blocks.AddDefaulted_GetRef();
	Block.Center = FVector2D(Frame.TransformPosition(Local.GetCenter()));
	Block.AxisX = FVector2D(AxisX).GetSafeNormal();
	if (Block.AxisX.IsZero())
	{
		Block.AxisX = FVector2D(1.0, 0.0);
	}
	Block.HalfSize = FVector2D(Extent);
}

FSLPlantClearings FSLPlantClearings::Cut(const FBox2D& Area, double ReachCm) const
{
	const FVector2D Center = Area.GetCenter();
	const double RadiusCm = Area.GetExtent().Size() + ReachCm;
	FSLPlantClearings Near;
	for (const FBlock& Block : Blocks)
	{
		if (Block.GetDistCm(Center) <= RadiusCm)
		{
			Near.Blocks.Add(Block);
		}
	}
	if (Roads.IsValid())
	{
		const FSLLanePlace Lane = Roads->FindNearestLane(FVector(Center, 0.0));
		if (Lane.Lane != INDEX_NONE && FVector2D::Distance(FVector2D(Lane.Position), Center) <= RadiusCm + MaxRoadHalfCm + MaxHeightStepCm)
		{
			Near.Roads = Roads;
		}
	}
	return Near;
}

bool FSLPlantClearings::IsFree(const FVector& Place, double RoadGapCm, double BlockGapCm) const
{
	const FVector2D Flat(Place);
	for (const FBlock& Block : Blocks)
	{
		if (Block.GetDistCm(Flat) < BlockGapCm)
		{
			return false;
		}
	}
	// Die Suche im Netz ist räumlich. Der zweite Blick findet eine Brücke, wenn unten eine andere Straße näher liegt.
	return IsFreeOfRoads(Place, RoadGapCm) && IsFreeOfRoads(Place + FVector(0.0, 0.0, BridgeHeightCm), RoadGapCm);
}

bool FSLPlantClearings::IsFreeOfRoads(const FVector& Place, double GapCm) const
{
	if (!Roads.IsValid())
	{
		return true;
	}
	const FSLLanePlace Nearest = Roads->FindNearestLane(Place);
	if (Nearest.Lane == INDEX_NONE)
	{
		return true;
	}
	const FSLRoadLane& Lane = Roads->GetData().Lanes[Nearest.Lane];
	const double TakenCm = Lane.WidthCm / 2.0 + Lane.SideWidthCm;
	return FVector2D::Distance(FVector2D(Nearest.Position), FVector2D(Place)) >= TakenCm + GapCm;
}
