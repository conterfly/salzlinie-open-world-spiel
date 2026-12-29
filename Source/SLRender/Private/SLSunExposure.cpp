#include "SLSunExposure.h"

namespace
{
	/** Steiler zur Sonne geneigt bringt nicht mehr als das. */
	constexpr double MaxFacing = 1.5;
}

FVector FSLSunExposure::GetSunDirection(int32 Part)
{
	// Osten ist +X, Süden +Y. Vormittags und nachmittags steht die Sonne 35 Grad hoch, mittags 60.
	static const FVector Directions[PartCount] = { FVector(0.819, 0.0, 0.574), FVector(0.0, 0.5, 0.866), FVector(-0.819, 0.0, 0.574) };
	return Directions[FMath::Clamp(Part, 0, PartCount - 1)];
}

FSLSunExposure FSLSunExposure::FromNormal(const FVector& Normal)
{
	const auto GetFacing = [&Normal](int32 Part)
	{
		const FVector ToSun = GetSunDirection(Part);
		return FMath::Clamp(FVector::DotProduct(Normal, ToSun) / ToSun.Z, 0.0, MaxFacing);
	};
	return { GetFacing(0), GetFacing(1), GetFacing(2) };
}

FSLSunExposure FSLSunExposure::FromSun(const FVector& ToSun)
{
	// Winkel von Süden aus, nach Westen positiv. Bis 30 Grad ist Mittag, ab 75 Grad ganz Vormittag oder Nachmittag.
	constexpr double NoonDeg = 30.0;
	constexpr double SideDeg = 75.0;
	const double FromSouthDeg = FMath::RadiansToDegrees(FMath::Atan2(-ToSun.X, ToSun.Y));
	const double Side01 = FMath::Clamp((FMath::Abs(FromSouthDeg) - NoonDeg) / (SideDeg - NoonDeg), 0.0, 1.0);
	return { FromSouthDeg < 0.0 ? Side01 : 0.0, 1.0 - Side01, FromSouthDeg < 0.0 ? 0.0 : Side01 };
}
