#include "SLLightDef.h"

#include "Engine/TextureLightProfile.h"

double USLLightDef::GetCdTowards(const FVector& LocalDirection) const
{
	const double CosAngle = LocalDirection.GetSafeNormal().X;
	const double CosOuter = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(ConeDeg)));
	const double CosInner = FMath::Cos(FMath::DegreesToRadians(static_cast<double>(FMath::Min(InnerConeDeg, ConeDeg))));
	// Rand des Kegels wie in SpotAttenuation der Engine
	const double Cone01 = FMath::Square(FMath::Clamp((CosAngle - CosOuter) / FMath::Max(CosInner - CosOuter, 0.0001), 0.0, 1.0));
	if (HasProfile())
	{
		return Cone01 * Profile.GetCdTowards(LocalDirection) * FluxLm / ProfileFluxLm;
	}
	return Cone01 * FluxLm / (UE_DOUBLE_TWO_PI * (1.0 - CosOuter));
}

double USLLightDef::GetLx(const FTransform& Lamp, const FVector& Place, const FVector& Normal) const
{
	constexpr double CmPerMeter = 100.0;
	const FVector Way = (Place - Lamp.GetLocation()) / CmPerMeter;
	const double DistanceSquared = Way.SizeSquared();
	const double RangeSquared = FMath::Square(static_cast<double>(RangeM));
	if (DistanceSquared >= RangeSquared || DistanceSquared < UE_DOUBLE_SMALL_NUMBER)
	{
		return 0.0;
	}
	// Am Rand der Reichweite blendet die Engine das Licht weich aus (RadialAttenuation).
	const double Fade01 = FMath::Square(1.0 - FMath::Square(DistanceSquared / RangeSquared));
	const double CosNormal = FMath::Max(-(Way.GetSafeNormal() | Normal.GetSafeNormal()), 0.0);
	return GetCdTowards(Lamp.InverseTransformVectorNoScale(Way)) * CosNormal * Fade01 / DistanceSquared;
}
