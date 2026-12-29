#include "SLTypes.h"

namespace
{
	/** Druck wächst mit Tiefe hoch diesem Wert (Bekker). 0,8 liegt zwischen Sand (1,1) und Ton (0,5). */
	constexpr float SinkExponent = 0.8f;

	/** So lang liegt ein Reifen auf hartem Boden auf. */
	constexpr float HardContactCm = 15.0f;

	/** 1 N/cm² = 10 kPa. */
	constexpr float KpaPerNcm2 = 10.0f;
}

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

float FSLSurfaceState::GetSinkCm(float PressureKpa) const
{
	if (SoftDepthCm <= 0.0f || StiffnessKpa <= 0.0f || PressureKpa <= 0.0f)
	{
		return 0.0f;
	}
	// Unter der weichen Schicht liegt fester Boden, tiefer geht es nicht.
	return FMath::Min(FMath::Pow(PressureKpa / StiffnessKpa, 1.0f / SinkExponent), SoftDepthCm);
}

float FSLSurfaceState::GetTireSinkCm(float LoadN, float WidthCm, float RadiusCm) const
{
	if (WidthCm <= 0.0f || LoadN <= 0.0f)
	{
		return 0.0f;
	}
	// Einsinken macht die Auflage länger und den Druck kleiner. Halbe Schritte finden das Gleichgewicht ohne Hin und Her.
	constexpr int32 StepCount = 6;
	float SinkCm = 0.0f;
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		const float ContactCm = FMath::Sqrt(FMath::Square(HardContactCm) + 2.0f * RadiusCm * SinkCm);
		const float NextCm = GetSinkCm(LoadN / (WidthCm * ContactCm) * KpaPerNcm2);
		SinkCm = Step == 0 ? NextCm / 2.0f : (SinkCm + NextCm) / 2.0f;
	}
	return FMath::Min(SinkCm, RadiusCm);
}

float FSLSurfaceState::GetTireResistance(float LoadN, float WidthCm, float RadiusCm) const
{
	const float SinkCm = GetTireSinkCm(LoadN, WidthCm, RadiusCm);
	if (SinkCm <= 0.0f)
	{
		return RollingResistance;
	}
	// Kraft, um die Rinne zu drücken: Breite mal Druck, aufsummiert über die Tiefe.
	const float PushN = WidthCm * StiffnessKpa / KpaPerNcm2 * FMath::Pow(SinkCm, SinkExponent + 1.0f) / (SinkExponent + 1.0f);
	return RollingResistance + PushN / LoadN;
}
