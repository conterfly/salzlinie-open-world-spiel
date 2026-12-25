#include "SLBuildingTypes.h"

FTransform FSLRectSides::GetFrame(int32 Side, double LengthCm, double WidthCm)
{
	const FVector Corners[Count] =
	{
		FVector(0.0, 0.0, 0.0),
		FVector(LengthCm, 0.0, 0.0),
		FVector(LengthCm, -WidthCm, 0.0),
		FVector(0.0, -WidthCm, 0.0)
	};
	return FTransform(FRotator(0.0, -90.0 * Side, 0.0), Corners[Side]);
}
