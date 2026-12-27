#include "SLVehicleSpec.h"

#include "SLTireCurve.h"
#include "SLVehiclePhys.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Massenverteilung im Rad: 0,5 wäre eine volle Scheibe, 1 ein dünner Ring. */
	constexpr double WheelInertiaShare = 0.6;

	double ToRadS(double Rpm)
	{
		return Rpm / SLVehicleUnits::RpmPerRadS;
	}

	FSLDrivelineSpec MakeDriveline(const USLVehiclePhys& Phys)
	{
		FSLDrivelineSpec Spec;
		for (const float Factor : Phys.GearFactor)
		{
			Spec.Ratios.Add(Factor * Phys.FinalDriveFactor);
		}
		Spec.ReverseRatio = Phys.ReverseGearFactor * Phys.FinalDriveFactor;
		Spec.IdleRadS = ToRadS(Phys.IdleRpm);
		Spec.PeakRadS = ToRadS(Phys.PeakTorqueRpm);
		Spec.LimitRadS = ToRadS(Phys.LimitRpm);
		Spec.LaunchRadS = ToRadS(Phys.LaunchRpm);
		Spec.UpshiftRadS = ToRadS(Phys.UpshiftRpm);
		Spec.EcoUpshiftRadS = ToRadS(Phys.EcoUpshiftRpm);
		Spec.PeakNm = Phys.PeakTorqueNm;
		Spec.IdleNm = Phys.PeakTorqueNm * Phys.IdleTorquePct / 100.0;
		Spec.LimitNm = Phys.PeakTorqueNm * Phys.LimitTorquePct / 100.0;
		Spec.BrakeNm = Phys.EngineBrakeNm;
		Spec.InertiaKgM2 = Phys.EngineInertiaKgM2;
		Spec.ShiftSec = Phys.ShiftSec;
		Spec.Efficiency01 = 1.0 - Phys.DriveLossPct / 100.0;
		Spec.DiffLockNm = Phys.DiffLockNm;
		return Spec;
	}

	/** Kräfte einer Achse. Lage und Seite der Räder ergänzt AddAxle. */
	FSLWheelSpec MakeWheel(const USLVehiclePhys& Phys, bool bFront)
	{
		const double AxleLoad01 = (bFront ? Phys.FrontLoadPct : 100.0 - Phys.FrontLoadPct) / 100.0;
		const double CornerKg = Phys.MassKg * AxleLoad01 / 2.0;
		const double SpringRadS = UE_DOUBLE_TWO_PI * (bFront ? Phys.FrontSpringHz : Phys.RearSpringHz);
		const double CriticalDamping = 2.0 * CornerKg * SpringRadS;

		FSLWheelSpec Wheel;
		Wheel.RadiusM = Phys.WheelRadiusCm / 100.0;
		Wheel.InertiaKgM2 = WheelInertiaShare * Phys.WheelMassKg * FMath::Square(Wheel.RadiusM);
		Wheel.StaticLoadN = CornerKg * SLVehicleUnits::GravityMs2;
		Wheel.SpringNPerM = CornerKg * FMath::Square(SpringRadS);
		Wheel.BumpDamping = CriticalDamping * Phys.BumpDampingPct / 100.0;
		Wheel.ReboundDamping = CriticalDamping * Phys.ReboundDampingPct / 100.0;
		Wheel.BumpTravelM = Phys.SpringTravelCm / 100.0 * Phys.BumpTravelPct / 100.0;
		Wheel.DroopTravelM = Phys.SpringTravelCm / 100.0 - Wheel.BumpTravelM;
		Wheel.BrakeNm = bFront ? Phys.FrontBrakeNm : Phys.RearBrakeNm;
		Wheel.HandbrakeNm = bFront ? 0.0 : Phys.HandbrakeNm;
		Wheel.DriveShare = (bFront ? Phys.FrontDrivePct : 100.0 - Phys.FrontDrivePct) / 200.0;
		Wheel.SideGripFactor = bFront ? 1.0 : Phys.RearSideGripFactor;
		Wheel.bSteered = bFront;
		return Wheel;
	}

	void AddAxle(const USLVehiclePhys& Phys, bool bFront, FSLVehicleSpec& Spec)
	{
		const double TrackM = bFront ? Phys.FrontTrackM : Phys.RearTrackM;
		const double AntiRollNmPerRad = FMath::RadiansToDegrees(static_cast<double>(bFront ? Phys.FrontAntiRollNm : Phys.RearAntiRollNm));

		FSLAxleSpec Axle;
		Axle.Left = Spec.Wheels.Num();
		Axle.Right = Axle.Left + 1;
		Axle.AntiRollNPerM = AntiRollNmPerRad / FMath::Square(TrackM);
		Spec.Axles.Add(Axle);

		FSLWheelSpec Wheel = MakeWheel(Phys, bFront);
		for (const double Side : { -0.5, 0.5 })
		{
			Wheel.MountM = FVector((bFront ? 0.5 : -0.5) * Phys.WheelbaseM, Side * TrackM, Wheel.RadiusM) - Spec.MassCenterM;
			Spec.Wheels.Add(Wheel);
		}
	}
}

FSLVehicleSpec FSLVehicleSpec::Make(const USLVehiclePhys& Phys)
{
	FSLVehicleSpec Spec;
	Spec.MassKg = Phys.MassKg;
	Spec.InertiaKgM2 = FVector(Phys.RollInertiaKgM2, Phys.PitchInertiaKgM2, Phys.YawInertiaKgM2);
	Spec.MassCenterM = FVector((Phys.FrontLoadPct / 100.0 - 0.5) * Phys.WheelbaseM, 0.0, Phys.MassHeightM);
	Spec.WheelbaseM = Phys.WheelbaseM;
	Spec.DragAreaM2 = Phys.DragAreaM2;
	Spec.SideDragAreaM2 = Phys.SideDragAreaM2;
	AddAxle(Phys, /*bFront*/ true, Spec);
	AddAxle(Phys, /*bFront*/ false, Spec);
	Spec.Tire = USLTireModel::MakeSpec(Phys.GetTireCurve());
	Spec.Driveline = MakeDriveline(Phys);

	Spec.PedalSec = Phys.PedalSec;
	Spec.AbsSlip = Spec.Tire.PeakSlip.X * Phys.AbsSlipPct / 100.0;
	Spec.TractionSlip = Spec.Tire.PeakSlip.X * Phys.TractionSlipPct / 100.0;
	Spec.MaxSteerRad = FMath::DegreesToRadians(static_cast<double>(Phys.MaxSteerDeg));
	Spec.FastSteerRad = FMath::DegreesToRadians(static_cast<double>(Phys.FastSteerDeg));
	Spec.SteerLimitMs = Phys.SteerLimitKmh / SLVehicleUnits::KmhPerMs;
	Spec.SteerFalloff = Phys.SteerFalloffExponent;
	Spec.SteerInSec = Phys.SteerInSec;
	Spec.SteerOutSec = Phys.SteerOutSec;
	Spec.Ackermann01 = Phys.AckermannPct / 100.0;
	Spec.SteerYieldRad = FMath::DegreesToRadians(static_cast<double>(Phys.SteerYieldDeg));
	return Spec;
}

double FSLVehicleSpec::GetMaxSteerRad(double SpeedMs) const
{
	const double Slow01 = 1.0 - FMath::Clamp(FMath::Abs(SpeedMs) / SteerLimitMs, 0.0, 1.0);
	return FMath::Lerp(FastSteerRad, MaxSteerRad, FMath::Pow(Slow01, SteerFalloff));
}
