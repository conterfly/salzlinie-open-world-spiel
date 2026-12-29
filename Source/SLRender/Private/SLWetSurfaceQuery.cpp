#include "SLWetSurfaceQuery.h"

#include "SLServices.h"
#include "SLWetnessSettings.h"
#include "SLWetnessSubsystem.h"

FSLSurfaceState USLWetSurfaceQuery::QuerySurface(FVector Location) const
{
	const USLServices* const Services = USLServices::Get(this);
	FSLSurfaceState State = Services != nullptr ? Services->FindWrapped<ISLSurfaceQuery>()->QuerySurface(Location) : FSLSurfaceState();
	AddWeather(Location, State);
	return State;
}

void USLWetSurfaceQuery::AddWeather(const FVector& Location, FSLSurfaceState& InOutState) const
{
	const USLWetnessSubsystem* const Wetness = GetWetness();
	if (Wetness == nullptr || !InOutState.Type.IsValid())
	{
		return;
	}
	const USLWetnessSettings& Values = Wetness->GetSettings();
	const FSLGroundWater Water = Wetness->GetGroundWater(Location, InOutState.Normal);
	InOutState.TemperatureC = static_cast<float>(Water.TemperatureC);
	const FSLSoilRow* const Soil = Values.FindSoil(InOutState.Type);

	// Ist der Boden schon nass gemeldet, z. B. in einem Test, zählt der größere Wert.
	const float WetPct = static_cast<float>(100.0 * Water.Wet01);
	if (WetPct > InOutState.WetnessPct)
	{
		InOutState.WetnessPct = WetPct;
		InOutState.Friction *= Soil == nullptr ? Values.GetFrictionFactor(InOutState.Type, WetPct) : 1.0f;
	}
	if (Wetness->IsAnythingWet())
	{
		AddPuddle(*Wetness, Location, InOutState);
	}
	if (Soil != nullptr)
	{
		const double Moist01 = Values.FilmShare01 * Water.Wet01 + (1.0 - Values.FilmShare01) * Water.Soil01 * Soil->WaterHoldFactor;
		// Unter einer Pfütze ist alles aufgeweicht.
		InOutState.MoisturePct = InOutState.WaterDepthCm > 0.0f ? 100.0f : static_cast<float>(100.0 * FMath::Clamp(Moist01, 0.0, 1.0));
		AddSoil(*Soil, InOutState);
	}
}

void USLWetSurfaceQuery::AddSoil(const FSLSoilRow& Soil, FSLSurfaceState& InOutState)
{
	const FSLSoilPoint Point = Soil.GetPoint(InOutState.MoisturePct);
	InOutState.StiffnessKpa = Point.StiffnessKpa;
	InOutState.SoftDepthCm = Point.SoftDepthCm;
	InOutState.Friction *= Point.FrictionFactor;
	InOutState.HydroplaneFriction = FMath::Min(InOutState.HydroplaneFriction, InOutState.Friction);
	InOutState.RollingResistance *= Soil.RollingShare01;
	// Schon wenig Feuchte bindet den Staub.
	constexpr float DustFreePct = 25.0f;
	InOutState.Dust01 = Soil.DryDust01 * FMath::Clamp(1.0f - InOutState.MoisturePct / DustFreePct, 0.0f, 1.0f);
}

void USLWetSurfaceQuery::AddPuddle(const USLWetnessSubsystem& Wetness, const FVector& Location, FSLSurfaceState& InOutState)
{
	const USLWetnessSettings& Values = Wetness.GetSettings();
	// Mittel über die Breite eines Reifens. So wird der Rand einer Pfütze auf 30 cm weich, statt am Lenkrad zu rucken.
	constexpr double HalfTireCm = 15.0;
	constexpr int32 PointCount = 9;
	double DepthCm = 0.0;
	double Deep01 = 0.0;
	for (int32 Point = 0; Point < PointCount; ++Point)
	{
		const FVector Offset((Point % 3 - 1) * HalfTireCm, (Point / 3 - 1) * HalfTireCm, 0.0);
		const double HereCm = Wetness.GetDepthCmAt(Location + Offset);
		DepthCm += HereCm / PointCount;
		// Bei der halben Tiefe beginnt es, ab der ganzen schwimmt der Reifen auf.
		Deep01 += FMath::Clamp(HereCm / Values.HydroplaneDepthCm * 2.0 - 1.0, 0.0, 1.0) / PointCount;
	}
	if (DepthCm <= InOutState.WaterDepthCm)
	{
		return;
	}
	InOutState.WaterDepthCm = static_cast<float>(DepthCm);
	if (Deep01 > 0.0)
	{
		InOutState.HydroplaneSpeedKmh = Values.HydroplaneSpeedKmh;
		InOutState.HydroplaneFriction = FMath::Lerp(InOutState.Friction, FMath::Min(Values.HydroplaneFrictionFactor, InOutState.Friction), static_cast<float>(Deep01));
	}
}

const USLWetnessSubsystem* USLWetSurfaceQuery::GetWetness() const
{
	return Cast<USLWetnessSubsystem>(GetOuter());
}
