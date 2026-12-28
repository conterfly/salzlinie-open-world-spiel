#include "SLWind.h"

double FSLWind::GetTipCm(double SpeedMs)
{
	// Zwei gemessene Punkte aus dem Master. Eine Potenz geht genau durch beide und durch 0.
	constexpr double LowSpeedMs = 10.0;
	constexpr double LowTipCm = 15.0;
	constexpr double HighTipCm = 60.0;
	static const double Exponent = FMath::Loge(HighTipCm / LowTipCm) / FMath::Loge(MaxSpeedMs / LowSpeedMs);
	const double Speed = FMath::Clamp(SpeedMs, 0.0, MaxSpeedMs);
	return LowTipCm * FMath::Pow(Speed / LowSpeedMs, Exponent);
}
