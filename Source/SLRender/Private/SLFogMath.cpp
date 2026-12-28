#include "SLFogMath.h"

namespace
{
	constexpr double FogCmPerM = 100.0;

	/** Die Engine teilt Dichte und Höhenabnahme der Komponente durch 1000. */
	constexpr double ComponentScale = 1000.0;

	/** Nach so vielen Halbierungen ist der Kontrast 1,9 %. Bei 5,64 wären es genau 2 %. */
	constexpr double HalvingCount = 5.7;
}

double FSLFogMath::GetDensity(double SightM)
{
	constexpr double MinSightM = 1.0;
	return HalvingCount * ComponentScale / (FMath::Max(SightM, MinSightM) * FogCmPerM);
}

double FSLFogMath::GetContrast01(double Density, double FalloffFactor, double DistanceM, double HeightM)
{
	const double AtHeight = Density / ComponentScale * FMath::Pow(2.0, -FalloffFactor / ComponentScale * HeightM * FogCmPerM);
	return FMath::Pow(2.0, -AtHeight * DistanceM * FogCmPerM);
}
