#include "SLFuelComponent.h"
#include "SLCarModel.h"
#include "SLVehicleMovement.h"
#include "SLVehicleUnits.h"

namespace
{
	constexpr double SecPerHour = 3600.0;

	/** Verbrauch im Leerlauf eines warmen Motors. */
	constexpr double IdleLitersPerHour = 0.8;

	/** So lange läuft der Motor nach dem letzten Tropfen noch, erst dann ist die Leitung leer. */
	constexpr double LineSec = 5.0;

	/** Rollwiderstand auf trockenem Asphalt, wie FSLSurfaceState ihn vorgibt. */
	constexpr double AsphaltRolling = 0.013;
	constexpr double CruiseMs = 100.0 / SLVehicleUnits::KmhPerMs;
}

USLFuelComponent::USLFuelComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

double USLFuelComponent::GetCruisePowerW(const FSLVehicleSpec& Spec)
{
	const double RollN = AsphaltRolling * Spec.MassKg * SLVehicleUnits::GravityMs2;
	const double AirN = 0.5 * SLVehicleUnits::AirDensityKgM3 * Spec.DragAreaM2 * FMath::Square(CruiseMs);
	return (RollN + AirN) * CruiseMs / Spec.Driveline.Efficiency01;
}

void USLFuelComponent::Setup(const USLCarModel& Model, USLVehicleMovement& NewMovement)
{
	Movement = &NewMovement;
	TankL = Model.TankL;
	Liters = TankL;
	GameFactor = Model.FuelGameFactor;
	EmptySec = 0.0;
	// Bei 100 km/h ist eine Stunde genau 100 km. Was über den Leerlauf hinausgeht, bringt die Leistung auf die Straße.
	const double WorkLiters = FMath::Max(Model.LitersPer100Km - IdleLitersPerHour, 0.0);
	LitersPerJoule = WorkLiters / (GetCruisePowerW(NewMovement.GetSpec()) * SecPerHour);
	NewMovement.SetEngineOn(false);
	NewMovement.SetFuel01(1.0f);
}

double USLFuelComponent::GetLitersPerHour(double PowerW) const
{
	return (IdleLitersPerHour + FMath::Max(PowerW, 0.0) * LitersPerJoule * SecPerHour) * GameFactor;
}

double USLFuelComponent::GetPowerW() const
{
	const FSLVehicleReadout Readout = Movement->GetReadout();
	const FSLDrivelineSpec& Engine = Movement->GetSpec().Driveline;
	const double RadS = Readout.EngineRpm / SLVehicleUnits::RpmPerRadS;
	const double PushNm = Readout.Throttle01 * Movement->GetCondition().PowerFactor * Engine.GetFullTorqueNm(RadS);
	const double DragNm = (1.0 - Readout.Throttle01) * Engine.BrakeNm * RadS / Engine.LimitRadS;
	return FMath::Max((PushNm - DragNm) * RadS, 0.0);
}

void USLFuelComponent::Step(double DeltaSec, bool bWanted)
{
	if (Movement == nullptr)
	{
		return;
	}
	if (Movement->IsEngineOn())
	{
		SetLiters(Liters - GetLitersPerHour(GetPowerW()) * DeltaSec / SecPerHour);
	}
	EmptySec = Liters <= 0.0 ? EmptySec + DeltaSec : 0.0;
	Movement->SetEngineOn(bWanted && EmptySec < LineSec);
}

double USLFuelComponent::Refuel(double MoreLiters)
{
	const double Before = Liters;
	SetLiters(Liters + FMath::Max(MoreLiters, 0.0));
	return Liters - Before;
}

void USLFuelComponent::SetLiters(double NewLiters)
{
	Liters = FMath::Clamp(NewLiters, 0.0, TankL);
	if (Movement != nullptr)
	{
		Movement->SetFuel01(static_cast<float>(GetFuel01()));
	}
}
