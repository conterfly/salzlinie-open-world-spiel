#include "SLDriveline.h"

namespace
{
	/** So lange bleibt ein Gang mindestens drin. */
	constexpr double MinGearSec = 0.4;

	/** Zurückgeschaltet wird, wenn der kleinere Gang danach höchstens diesen Anteil der Schaltdrehzahl erreicht. */
	constexpr double DownshiftRoom01 = 0.85;

	/** Unter diesem Vielfachen der Leerlaufdrehzahl quält sich der Motor. */
	constexpr double LugIdleFactor = 1.4;

	/** Mit Vollgas schaltet die Automatik unter diesem Anteil der Schaltdrehzahl zurück. */
	constexpr double KickdownShare01 = 0.62;

	/** Zeit, in der sich die Drehzahl beim Anfahren und Schalten angleicht. */
	constexpr double RevSec = 0.08;

	/** So schnell läuft ein abgestellter Motor aus. */
	constexpr double SpinDownSec = 0.35;
}

double FSLDrivelineSpec::GetFullTorqueNm(double EngineRadS) const
{
	if (EngineRadS > LimitRadS)
	{
		return 0.0;
	}
	const bool bBelowPeak = EngineRadS < PeakRadS;
	const double EdgeRadS = bBelowPeak ? IdleRadS : LimitRadS;
	const double Away01 = FMath::Clamp((EngineRadS - PeakRadS) / (EdgeRadS - PeakRadS), 0.0, 1.0);
	return FMath::Lerp(PeakNm, bBelowPeak ? IdleNm : LimitNm, FMath::Square(Away01));
}

double FSLDrivelineSpec::GetRatio(int32 Gear) const
{
	if (Gear < 0)
	{
		return -ReverseRatio;
	}
	return Ratios.IsValidIndex(Gear - 1) ? Ratios[Gear - 1] : 0.0;
}

void FSLDriveline::Reset(const FSLDrivelineSpec& Spec, double RoadWheelRadS)
{
	Gear = 1;
	while (Gear < Spec.Ratios.Num() && RoadWheelRadS * Spec.GetRatio(Gear) > Spec.UpshiftRadS)
	{
		++Gear;
	}
	EngineRadS = FMath::Clamp(RoadWheelRadS * Spec.GetRatio(Gear), Spec.IdleRadS, Spec.LimitRadS);
	ShiftLeftSec = 0.0;
	GearSec = 0.0;
	bCoupled = false;
}

double FSLDriveline::GetCoupledInertiaKgM2(const FSLDrivelineSpec& Spec) const
{
	return bCoupled ? Spec.InertiaKgM2 * FMath::Square(Spec.GetRatio(Gear)) : 0.0;
}

void FSLDriveline::SetDirection(int32 Direction)
{
	if (Direction < 0 && Gear > 0)
	{
		Gear = -1;
		ShiftLeftSec = 0.0;
	}
	else if (Direction > 0 && Gear < 0)
	{
		Gear = 1;
		ShiftLeftSec = 0.0;
	}
}

void FSLDriveline::StartShift(int32 NewGear, const FSLDrivelineSpec& Spec)
{
	Gear = NewGear;
	ShiftLeftSec = Spec.ShiftSec;
	GearSec = 0.0;
}

void FSLDriveline::ChooseGear(double DeltaSec, double RoadWheelRadS, double Throttle01, const FSLDrivelineSpec& Spec)
{
	GearSec += DeltaSec;
	if (Gear < 1 || IsShifting() || GearSec < MinGearSec)
	{
		return;
	}
	const double UpRadS = FMath::Lerp(Spec.EcoUpshiftRadS, Spec.UpshiftRadS, Throttle01);
	if (Gear < Spec.Ratios.Num() && RoadWheelRadS * Spec.GetRatio(Gear) > UpRadS)
	{
		StartShift(Gear + 1, Spec);
		return;
	}
	// Mehrere Gänge auf einmal, sonst dauert der Kickdown zu lange.
	const double DownRadS = FMath::Lerp(Spec.IdleRadS * LugIdleFactor, Spec.UpshiftRadS * KickdownShare01, Throttle01);
	int32 Lower = Gear;
	while (Lower > 1 && RoadWheelRadS * Spec.GetRatio(Lower) < DownRadS && RoadWheelRadS * Spec.GetRatio(Lower - 1) < UpRadS * DownshiftRoom01)
	{
		--Lower;
	}
	if (Lower != Gear)
	{
		StartShift(Lower, Spec);
	}
}

double FSLDriveline::Advance(double DeltaSec, double Throttle01, const FSLDriveLoad& Load, double PowerFactor, const FSLDrivelineSpec& Spec)
{
	if (!bRunning)
	{
		bCoupled = false;
		ShiftLeftSec = 0.0;
		EngineRadS *= FMath::Exp(-DeltaSec / SpinDownSec);
		return 0.0;
	}
	const double Ratio = Spec.GetRatio(Gear);
	const double GearboxRadS = Load.WheelRadS * Ratio;

	// Bis zu dieser Drehzahl rutscht der Wandler, danach sind Motor und Räder fest verbunden.
	const double StallRadS = FMath::Lerp(Spec.IdleRadS, Spec.LaunchRadS, Throttle01);
	const double FollowRadS = FMath::Clamp(GearboxRadS, StallRadS, Spec.LimitRadS);
	const double Blend01 = 1.0 - FMath::Exp(-DeltaSec / RevSec);
	bCoupled = !IsShifting() && GearboxRadS >= StallRadS;
	if (IsShifting())
	{
		ShiftLeftSec = FMath::Max(ShiftLeftSec - DeltaSec, 0.0);
		EngineRadS = FMath::Lerp(EngineRadS, FollowRadS, Blend01);
		return 0.0;
	}
	if (!bCoupled)
	{
		EngineRadS = FMath::Lerp(EngineRadS, StallRadS, Blend01);
		const double SlipTorqueNm = Throttle01 * PowerFactor * Spec.GetFullTorqueNm(EngineRadS) * Spec.Efficiency01 * FMath::Abs(Ratio);
		return FMath::Min(SlipTorqueNm, Load.MaxTorqueNm) * FMath::Sign(Ratio);
	}

	EngineRadS = GearboxRadS;
	const double EngineNm = Throttle01 * PowerFactor * Spec.GetFullTorqueNm(EngineRadS) - (1.0 - Throttle01) * Spec.BrakeNm * EngineRadS / Spec.LimitRadS;
	const double WheelNm = FMath::Min(EngineNm * Spec.Efficiency01 * FMath::Abs(Ratio), Load.MaxTorqueNm) * FMath::Sign(Ratio);

	// Der Motor muss mit beschleunigt werden: Sein Schwung wirkt mit dem Quadrat der Übersetzung.
	const double EngineInertia = GetCoupledInertiaKgM2(Spec);
	const double WheelRadS2 = (WheelNm * Load.Mobility + Load.GroundRadS2) / (1.0 + EngineInertia * Load.Mobility);
	return WheelNm - EngineInertia * WheelRadS2;
}
