#include "SLWetSurfaceQuery.h"

#include "SLServices.h"
#include "SLWetnessSettings.h"
#include "SLWetnessSubsystem.h"

FSLSurfaceState USLWetSurfaceQuery::QuerySurface(FVector Location) const
{
	const USLServices* const Services = USLServices::Get(this);
	FSLSurfaceState State = Services != nullptr ? Services->FindWrapped<ISLSurfaceQuery>()->QuerySurface(Location) : FSLSurfaceState();
	AddWater(Location, State);
	return State;
}

void USLWetSurfaceQuery::AddWater(const FVector& Location, FSLSurfaceState& InOutState) const
{
	const USLWetnessSubsystem* const Wetness = GetWetness();
	if (Wetness == nullptr || !Wetness->IsAnythingWet() || !InOutState.Type.IsValid())
	{
		return;
	}
	const USLWetnessSettings& Values = Wetness->GetSettings();

	// Ist der Boden schon nass gemeldet, z. B. in einem Test, zählt der größere Wert.
	const float WetPct = static_cast<float>(100.0 * Wetness->GetWet01At(Location, FVector::UpVector));
	if (WetPct > InOutState.WetnessPct)
	{
		InOutState.WetnessPct = WetPct;
		InOutState.Friction *= Values.GetFrictionFactor(InOutState.Type, WetPct);
	}

	// Mittel über die Breite eines Reifens. So wird der Rand einer Pfütze auf 30 cm weich, statt am Lenkrad zu rucken.
	constexpr double HalfTireCm = 15.0;
	const FVector Offsets[] = { FVector::ZeroVector, FVector(HalfTireCm, 0.0, 0.0), FVector(-HalfTireCm, 0.0, 0.0), FVector(0.0, HalfTireCm, 0.0), FVector(0.0, -HalfTireCm, 0.0) };
	double DepthCm = 0.0;
	for (const FVector& Offset : Offsets)
	{
		DepthCm += Wetness->GetDepthCmAt(Location + Offset) / UE_ARRAY_COUNT(Offsets);
	}
	if (DepthCm <= InOutState.WaterDepthCm)
	{
		return;
	}
	InOutState.WaterDepthCm = static_cast<float>(DepthCm);
	// Bei der halben Tiefe beginnt es, ab der ganzen schwimmt der Reifen auf.
	const float Deep01 = FMath::Clamp(static_cast<float>(DepthCm) / Values.HydroplaneDepthCm * 2.0f - 1.0f, 0.0f, 1.0f);
	if (Deep01 > 0.0f)
	{
		InOutState.HydroplaneSpeedKmh = Values.HydroplaneSpeedKmh;
		InOutState.HydroplaneFriction = FMath::Lerp(InOutState.Friction, FMath::Min(Values.HydroplaneFrictionFactor, InOutState.Friction), Deep01);
	}
}

const USLWetnessSubsystem* USLWetSurfaceQuery::GetWetness() const
{
	return Cast<USLWetnessSubsystem>(GetOuter());
}
