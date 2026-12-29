#include "SLCarPaintSet.h"

float FSLCarPaint::GetWeight(ESLCarClass CarClass) const
{
	switch (CarClass)
	{
	case ESLCarClass::Compact:
		return CompactFactor;
	case ESLCarClass::Sedan:
		return SedanFactor;
	case ESLCarClass::OffRoad:
		return OffRoadFactor;
	case ESLCarClass::Van:
		return VanFactor;
	default:
		return SportsFactor;
	}
}

TArray<int32> USLCarPaintSet::GetPaintsFor(ESLCarClass CarClass) const
{
	TArray<int32> Result;
	for (int32 Index = 0; Index < Paints.Num(); ++Index)
	{
		if (Paints[Index].GetWeight(CarClass) > 0.0f)
		{
			Result.Add(Index);
		}
	}
	return Result;
}

int32 USLCarPaintSet::Choose(ESLCarClass CarClass, double Roll01) const
{
	const TArray<int32> Allowed = GetPaintsFor(CarClass);
	double Sum = 0.0;
	for (const int32 Index : Allowed)
	{
		Sum += Paints[Index].GetWeight(CarClass);
	}
	double Left = FMath::Clamp(Roll01, 0.0, 1.0) * Sum;
	for (const int32 Index : Allowed)
	{
		Left -= Paints[Index].GetWeight(CarClass);
		if (Left <= 0.0)
		{
			return Index;
		}
	}
	return Allowed.IsEmpty() ? INDEX_NONE : Allowed.Last();
}
