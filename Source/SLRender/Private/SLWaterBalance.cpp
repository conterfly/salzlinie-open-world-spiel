#include "SLWaterBalance.h"

#include "SLWetnessSettings.h"

namespace
{
	/** Zu diesen Regenmengen gehören WetSec und HeavyWetSec. */
	constexpr double LightRainMmH = 6.0;
	constexpr double HeavyRainMmH = 25.0;

	/** Weniger ist Nieseln in der Luft, das nicht liegen bleibt. */
	constexpr double MinRainMmH = 0.05;

	constexpr double DryingSecPerMin = 60.0;

	double GetSoilDrought01(double SoilMm, const USLWetnessSettings& Values)
	{
		return FMath::Clamp(1.0 - SoilMm / (Values.SoilCapacityMm * Values.DroughtStart01), 0.0, 1.0);
	}
}

FSLWaterBalance::FSLWaterBalance(const USLWetnessSettings& InSettings)
	: Settings(&InSettings)
	, SoilMm(FMath::Min(InSettings.StartSoilMm, InSettings.SoilCapacityMm))
	, Drought01(GetSoilDrought01(SoilMm, InSettings))
{
}

double FSLWaterBalance::GetWetPerSec(double RainMmH) const
{
	// Vierfacher Regen macht nur dreimal so schnell nass, der Rest läuft ab. Der Exponent folgt aus den beiden Zeiten.
	const double Exponent = FMath::Loge(Settings->WetSec / Settings->HeavyWetSec) / FMath::Loge(HeavyRainMmH / LightRainMmH);
	return FMath::Pow(RainMmH / LightRainMmH, Exponent) / Settings->WetSec;
}

double FSLWaterBalance::GetDryPerSec(const FSLDryingAir& Air) const
{
	const double Night = 1.0 / Settings->DryNightMin;
	const double Overcast = 1.0 / Settings->DryOvercastMin;
	const double Sun = 1.0 / Settings->DrySunMin;
	const double Day01 = FMath::Clamp(Air.GroundLux / Settings->OvercastLx, 0.0, 1.0);
	const double Sun01 = FMath::Clamp((Air.GroundLux - Settings->OvercastLx) / (Settings->SunLx - Settings->OvercastLx), 0.0, 1.0);
	constexpr double WarmC = 30.0;
	constexpr double CalmMs = 3.0;
	const double Warmth = FMath::Clamp(1.0 + Settings->WarmthShare01 * (Air.TemperatureC - WarmC), 0.2, 1.5);
	const double Wind = FMath::Clamp(1.0 + Settings->WindShare01 * (Air.WindMs - CalmMs), 0.5, 2.0);
	return (Night + (Overcast - Night) * Day01 + (Sun - Overcast) * Sun01 * Warmth) * Wind / DryingSecPerMin;
}

void FSLWaterBalance::Advance(double Seconds, double RainMmH, const FSLDryingAir& Air)
{
	if (!ensureMsgf(FMath::IsFinite(Seconds) && Seconds >= 0.0, TEXT("Die Wasserbilanz laeuft nur vorwaerts, nicht um %f s"), Seconds))
	{
		return;
	}
	if (RainMmH > MinRainMmH)
	{
		ForgetDryness();
		Wet01 = FMath::Min(Wet01 + Seconds * GetWetPerSec(RainMmH), 1.0);
		Fill01 = FMath::Min(Fill01 + Seconds * (RainMmH / LightRainMmH) / Settings->PuddleFillSec, 1.0);
		return;
	}
	const double DryPerSec = GetDryPerSec(Air);
	Wet01 = FMath::Max(Wet01 - Seconds * DryPerSec, MinShare);
	Fill01 = FMath::Max(Fill01 - Seconds * DryPerSec / Settings->PuddleDryFactor, MinShare);
}

void FSLWaterBalance::ForgetDryness()
{
	Wet01 = FMath::Max(Wet01, 0.0);
	Fill01 = FMath::Max(Fill01, 0.0);
}

void FSLWaterBalance::AdvanceSoil(double GameHours, double RainMm, double TemperatureC, double LossShare)
{
	if (!ensureMsgf(FMath::IsFinite(GameHours) && GameHours >= 0.0, TEXT("Das Bodenwasser rechnet nur vorwaerts, nicht um %f Stunden"), GameHours))
	{
		return;
	}
	constexpr double DayHours = 24.0;
	constexpr double MeanC = 20.0;
	constexpr double SharePerC = 0.05;
	// In Schritten von höchstens einem halben Tag, sonst hinge das Ergebnis nach dem Schlafen von der Bildrate ab.
	constexpr double MaxStepHours = 12.0;
	const int32 StepCount = FMath::Max(FMath::CeilToInt32(GameHours / MaxStepHours), 1);
	const double StepDays = GameHours / StepCount / DayHours;
	const double LossMm = Settings->SoilLossMm * LossShare * FMath::Clamp(1.0 + SharePerC * (TemperatureC - MeanC), 0.1, 3.0);
	for (int32 Step = 0; Step < StepCount; ++Step)
	{
		SoilMm = FMath::Clamp(SoilMm + RainMm / StepCount - LossMm * StepDays, 0.0, static_cast<double>(Settings->SoilCapacityMm));
		const double Target01 = GetSoilDrought01(SoilMm, *Settings);
		Drought01 = Target01 > Drought01
			? FMath::Min(Drought01 + StepDays / Settings->DroughtDays, Target01)
			: FMath::Max(Drought01 - StepDays / Settings->RecoverDays, Target01);
	}
}

double FSLWaterBalance::GetDepthCm(double HollowCm, double Fill01)
{
	return FMath::Max(FMath::Min(HollowCm, MaxPuddleCm) - MaxPuddleCm * (1.0 - Fill01), 0.0);
}

void FSLWaterBalance::SetWater(double NewWet01, double NewFill01)
{
	Wet01 = FMath::Clamp(NewWet01, MinShare, 1.0);
	Fill01 = FMath::Clamp(NewFill01, MinShare, 1.0);
}

void FSLWaterBalance::SetSoil(double NewSoilMm, double NewDrought01)
{
	SoilMm = FMath::Clamp(NewSoilMm, 0.0, static_cast<double>(Settings->SoilCapacityMm));
	Drought01 = FMath::Clamp(NewDrought01, 0.0, 1.0);
}

void FSLWaterBalance::Serialize(FArchive& Ar)
{
	Ar << Wet01 << Fill01 << SoilMm << Drought01;
	if (Ar.IsLoading())
	{
		SetWater(FMath::IsFinite(Wet01) ? Wet01 : 0.0, FMath::IsFinite(Fill01) ? Fill01 : 0.0);
		SetSoil(FMath::IsFinite(SoilMm) ? SoilMm : 0.0, FMath::IsFinite(Drought01) ? Drought01 : 0.0);
	}
}
