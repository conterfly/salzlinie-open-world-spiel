#include "SLTypes.h"

float FSLSurfaceState::GetFriction(float SpeedKmh) const
{
	if (HydroplaneSpeedKmh <= 0.0f)
	{
		return Friction;
	}
	// Das Aufschwimmen beginnt nicht schlagartig: Schon etwas langsamer liegt ein Teil des Profils auf Wasser.
	constexpr float StartShare = 0.85f;
	const float Lift01 = FMath::Clamp((SpeedKmh / HydroplaneSpeedKmh - StartShare) / (1.0f - StartShare), 0.0f, 1.0f);
	return FMath::Lerp(Friction, FMath::Min(HydroplaneFriction, Friction), Lift01);
}
