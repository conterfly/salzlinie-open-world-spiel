#include "SLTireModel.h"

#include "SLTireCurve.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Darunter Haftreibung statt Schlupfmodell (Modul 041, Sonderfälle): 0,5 km/h. */
	constexpr double StaticSpeedMs = 0.5 / SLVehicleUnits::KmhPerMs;

	/** Dämpfung im Stand. Sie wirkt wie der Schlupf, der in dieser Zeit dazukäme. */
	constexpr double DampingSec = 0.02;

	/** Ab diesem Tempo dämpft das Abrollen allein. */
	constexpr double DampingEndMs = 3.0;

	/** Auch ein stark überlasteter Reifen behält diesen Anteil seines Reibwerts. */
	constexpr double MinLoadFactor = 0.4;

	/** Schnellster Punkt im Reifen. Mit diesem Tempo läuft neuer Gummi durch die Aufstandsfläche. */
	double GetTransportMs(const FVector2D& GroundMs, double RimMs)
	{
		return FMath::Max3(FMath::Abs(GroundMs.X), FMath::Abs(GroundMs.Y), FMath::Abs(RimMs));
	}

	double GetDampingSec(const FVector2D& GroundMs, double RimMs)
	{
		return DampingSec * FMath::Clamp(1.0 - GetTransportMs(GroundMs, RimMs) / DampingEndMs, 0.0, 1.0);
	}
}

FSLTireSpec USLTireModel::MakeSpec(const USLTireCurve& Curve)
{
	FSLTireSpec Spec;
	Spec.PeakSlip = FVector2D(Curve.PeakSlipPct / 100.0, FMath::Tan(FMath::DegreesToRadians(static_cast<double>(Curve.PeakSlipDeg))));
	Spec.Grip = FVector2D(Curve.DriveGripFactor, Curve.SideGripFactor);
	Spec.ResponseM = FVector2D(Curve.DriveResponseCm, Curve.SideResponseCm) / 100.0;
	Spec.SlideLoss01 = Curve.SlideLossPct / 100.0;
	Spec.SlideSlip = Curve.SlideSlipFactor;
	Spec.Stiffness = Curve.StiffnessFactor;
	Spec.NominalLoadN = Curve.NominalLoadKg * SLVehicleUnits::GravityMs2;
	Spec.LoadLoss01 = Curve.LoadLossPct / 100.0;
	return Spec;
}

double USLTireModel::GetForce01(double Slip, const FSLTireSpec& Spec)
{
	if (Slip <= 1.0)
	{
		return 1.0 - FMath::Pow(1.0 - FMath::Max(Slip, 0.0), Spec.Stiffness);
	}
	return 1.0 - Spec.SlideLoss01 * FMath::SmoothStep(1.0, Spec.SlideSlip, Slip);
}

double USLTireModel::GetLoadFactor(double LoadN, const FSLTireSpec& Spec)
{
	return FMath::Max(1.0 - Spec.LoadLoss01 * (LoadN / Spec.NominalLoadN - 1.0), MinLoadFactor);
}

FVector2D USLTireModel::GetSteadySlip(const FVector2D& GroundMs, double RimMs)
{
	const double TransportMs = GetTransportMs(GroundMs, RimMs);
	return TransportMs > 0.0 ? FVector2D(RimMs - GroundMs.X, -GroundMs.Y) / TransportMs : FVector2D::ZeroVector;
}

FVector2D USLTireModel::AdvanceSlip(const FVector2D& Slip, const FVector2D& GroundMs, double RimMs, double DeltaSec, const FSLTireSpec& Spec)
{
	const FVector2D SlideMs(RimMs - GroundMs.X, -GroundMs.Y);
	const double TransportMs = GetTransportMs(GroundMs, RimMs);
	if (TransportMs < StaticSpeedMs)
	{
		const FVector2D Stretched = Slip + SlideMs * DeltaSec / Spec.ResponseM;
		const double Length = (Stretched / Spec.PeakSlip).Size();
		return Length > 1.0 ? Stretched / Length : Stretched;
	}
	// Rückwärts-Euler, damit es auch bei hohem Tempo und langem Schritt nicht schwingt
	const FVector2D Share = FVector2D(DeltaSec) / Spec.ResponseM;
	return (Slip + SlideMs * Share) / (FVector2D::UnitVector + Share * TransportMs);
}

FVector2D USLTireModel::GetDampingSlip(const FVector2D& GroundMs, double RimMs, const FSLTireSpec& Spec)
{
	return FVector2D(RimMs - GroundMs.X, -GroundMs.Y) * GetDampingSec(GroundMs, RimMs) / Spec.ResponseM;
}

FVector2D USLTireModel::GetForceN(const FVector2D& Slip, double LoadN, double Friction, const FSLTireSpec& Spec)
{
	const FVector2D Relative = Slip / Spec.PeakSlip;
	const double Length = Relative.Size();
	if (LoadN <= 0.0 || Length <= UE_DOUBLE_SMALL_NUMBER)
	{
		return FVector2D::ZeroVector;
	}
	// Ein rutschender Reifen bremst genau gegen seine Bewegung, ein rollender nach der Lage auf der Kurve.
	const double Slide01 = FMath::Clamp((Length - 1.0) / (Spec.SlideSlip - 1.0), 0.0, 1.0);
	const FVector2D Direction = FMath::Lerp(Relative / Length, Slip.GetSafeNormal(), Slide01).GetSafeNormal();
	return Direction * Spec.Grip * (GetForce01(Length, Spec) * GetLoadFactor(LoadN, Spec) * LoadN * Friction);
}

double USLTireModel::GetGainNPerMs(const FVector2D& Slip, const FVector2D& GroundMs, double RimMs, double LoadN, double Friction, double DeltaSec, const FSLTireSpec& Spec)
{
	const double Room01 = FMath::Max(1.0 - (Slip / Spec.PeakSlip).Size(), 0.0);
	const double PeakN = Spec.Grip.X * GetLoadFactor(LoadN, Spec) * LoadN * Friction;
	const double NPerSlip = Spec.Stiffness * FMath::Pow(Room01, Spec.Stiffness - 1.0) * PeakN / Spec.PeakSlip.X;
	return NPerSlip * (DeltaSec + GetDampingSec(GroundMs, RimMs)) / Spec.ResponseM.X;
}
