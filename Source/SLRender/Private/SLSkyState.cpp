#include "SLSkyState.h"

FSLSkyState FSLSkyState::Blend(const FSLSkyState& From, const FSLSkyState& To, double Alpha01)
{
	const float Alpha = static_cast<float>(FMath::Clamp(Alpha01, 0.0, 1.0));
	FSLSkyState Mixed;
	Mixed.Coverage01 = FMath::Lerp(From.Coverage01, To.Coverage01, Alpha);
	Mixed.MiddleCoverage01 = FMath::Lerp(From.MiddleCoverage01, To.MiddleCoverage01, Alpha);
	Mixed.HighCoverage01 = FMath::Lerp(From.HighCoverage01, To.HighCoverage01, Alpha);
	Mixed.DensityPerM = FMath::Lerp(From.DensityPerM, To.DensityPerM, Alpha);
	Mixed.TowerM = FMath::Lerp(From.TowerM, To.TowerM, Alpha);
	Mixed.Color = FMath::Lerp(From.Color, To.Color, Alpha);
	Mixed.Rain01 = FMath::Lerp(From.Rain01, To.Rain01, Alpha);
	return Mixed;
}

void FSLSkyState::Serialize(FArchive& Ar)
{
	Ar << Coverage01 << MiddleCoverage01 << HighCoverage01 << DensityPerM << TowerM << Color << Rain01;
}
