#include "SLPerfRouteTable.h"

#include "SLBuildingTypes.h"

TArray<FVector> FSLPerfRouteTable::GetM1Points()
{
	/** Augenhöhe */
	constexpr double HeightCm = 170.0;
	constexpr int32 PointsPerSide = 5;
	constexpr double OffsetCm = FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm / 2.0;
	constexpr double HalfLengthCm = FSLStreetDims::BlockLengthCm / 2.0 + OffsetCm;
	constexpr double HalfWidthCm = FSLStreetDims::BlockWidthCm / 2.0 + OffsetCm;
	const FVector Corners[] =
	{
		FVector(-HalfLengthCm, HalfWidthCm, HeightCm), FVector(HalfLengthCm, HalfWidthCm, HeightCm),
		FVector(HalfLengthCm, -HalfWidthCm, HeightCm), FVector(-HalfLengthCm, -HalfWidthCm, HeightCm)
	};

	TArray<FVector> Points;
	for (int32 Side = 0; Side < 4; ++Side)
	{
		for (int32 Point = 0; Point < PointsPerSide; ++Point)
		{
			Points.Add(FMath::Lerp(Corners[Side], Corners[(Side + 1) % 4], static_cast<double>(Point) / PointsPerSide));
		}
	}
	return Points;
}
