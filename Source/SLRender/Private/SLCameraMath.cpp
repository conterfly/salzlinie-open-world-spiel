#include "SLCameraMath.h"

double FSLCameraMath::GetFollowShare01(double DeltaTime, double LagSec)
{
	return LagSec > 0.0 ? 1.0 - FMath::Exp(-DeltaTime / LagSec) : 1.0;
}

FRotator FSLCameraMath::LimitTurn(const FRotator& From, const FRotator& To, double MaxDeg)
{
	const auto Limit = [MaxDeg](double FromDeg, double ToDeg)
	{
		return FRotator::NormalizeAxis(FromDeg + FMath::Clamp(FMath::FindDeltaAngleDegrees(FromDeg, ToDeg), -MaxDeg, MaxDeg));
	};
	return FRotator(Limit(From.Pitch, To.Pitch), Limit(From.Yaw, To.Yaw), Limit(From.Roll, To.Roll));
}

double FSLCameraMath::GetExposureSpeed(double Seconds, double RangeEv100)
{
	// Die Engine läuft geradlinig, bis 1,5 Blenden fehlen (r.EyeAdaptation.ExponentialTransitionDistance), danach
	// nähert sie sich exponentiell mit einer Zeitkonstante von 1,5 / Tempo.
	constexpr double ExponentialEv100 = 1.5;
	const double AllowedEv100 = FMath::Log2(1.1);
	const double EquivalentEv100 = FMath::Max(RangeEv100 - ExponentialEv100, 0.0) + ExponentialEv100 * FMath::Loge(ExponentialEv100 / AllowedEv100);
	return EquivalentEv100 / FMath::Max(Seconds, 0.01);
}

double FSLCameraMath::GetNearPlaneRadiusCm(double NearClipCm, double FovDeg)
{
	constexpr double AspectRatio = 16.0 / 9.0;
	const double HalfWidth = FMath::Tan(FMath::DegreesToRadians(FovDeg / 2.0));
	return NearClipCm * FMath::Sqrt(1.0 + HalfWidth * HalfWidth * (1.0 + 1.0 / (AspectRatio * AspectRatio)));
}
