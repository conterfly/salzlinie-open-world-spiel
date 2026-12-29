#include "SLVehicleDynamics.h"

#include "SLTireModel.h"
#include "SLVehicleSpec.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Darunter darf die Fahrtrichtung wechseln. */
	constexpr double TurnAroundMs = 0.5;

	/** Unter diesem Tempo hält das Auto ohne Gas von selbst, auch am Hang. */
	constexpr double HoldMs = 0.3;
	constexpr double HoldThrottle01 = 0.02;

	/** Unter diesem Tempo regelt das ABS nicht, damit das Auto ganz zum Stehen kommt. */
	constexpr double MinAbsMs = 1.0;

	/** So schnell darf die Lauffläche beim Regeln immer vom Boden abweichen, sonst käme das Auto nicht aus dem Stand. */
	constexpr double FreeSlideMs = 0.3;

	/** Zeit, in der ABS und Traktionshilfe ein Rad auf seine Zieldrehzahl bringen. */
	constexpr double SlipControlSec = 0.02;

	/** Härte des Endanschlags im Vergleich zur Feder. */
	constexpr double BumpStopFactor = 10.0;

	/** Auf dem letzten Stück beim Ausfedern gibt die Feder nach, bevor das Rad abhebt. */
	constexpr double DroopFadeM = 0.02;

	/** Ein Dämpfer drückt höchstens mit diesem Vielfachen der Radlast im Stand. */
	constexpr double MaxDampingFactor = 1.5;

	/** Steht das Auto so schräg zum Boden, trägt das Rad nicht mehr. */
	constexpr double MinUpDot = 0.3;

	/** Ab dieser Stufe im Boden erklimmt der Reifen eine Kante, statt nach oben zu springen. */
	constexpr double MinEdgeM = 0.005;

	/** Rollweg im Verhältnis zum Radius und Zeit, in der eine Kante erklommen ist. */
	constexpr double EdgeRollShare = 0.5;
	constexpr double EdgeSec = 0.1;

	double MoveToward(double Value, double Target, double MaxChange)
	{
		return Value + FMath::Clamp(Target - Value, -MaxChange, MaxChange);
	}

	/** Mindert den Schlupf in Fahrtrichtung in dem Maß, wie der Reifen schon seitlich gefordert ist. */
	double GetSlipRoom01(const FSLWheelMotion& Wheel, const FSLTireSpec& Tire)
	{
		constexpr double MinRoom = 0.04;
		return FMath::Sqrt(FMath::Max(1.0 - FMath::Square(Wheel.Slip.Y / Tire.PeakSlip.Y), MinRoom));
	}
}

struct FSLVehicleDynamics::FStep
{
	const FSLVehicleSpec& Spec;
	const FSLVehicleControls& Controls;
	const FSLVehicleCondition& Condition;
	TConstArrayView<FSLWheelGround> Ground;
	double DeltaSec = 0.0;
	double GravityMs2 = 0.0;

	/** Vorausberechnete Bewegung der Karosserie. */
	FSLBodyMotion Body;

	/** Weg des Schwerpunkts seit Beginn von Advance. */
	FVector ShiftM = FVector::ZeroVector;

	/** Kraft und Moment dieses Teilschritts. */
	FSLVehicleForces Forces{};
};

void FSLVehicleDynamics::Reset(const FSLVehicleSpec& Spec, double ForwardMs)
{
	Wheels.Reset();
	Wheels.SetNum(Spec.Wheels.Num());
	double DrivenRadS = 0.0;
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		Wheels[Index].SpinRadS = ForwardMs / Spec.Wheels[Index].RadiusM;
		DrivenRadS += Wheels[Index].SpinRadS * Spec.Wheels[Index].DriveShare;
	}
	Torques.Reset();
	Torques.SetNum(Spec.Wheels.Num());
	Driveline.Reset(Spec.Driveline, DrivenRadS);
	Throttle01 = 0.0;
	Brake01 = 0.0;
	Handbrake01 = 0.0;
	Steer = 0.0;
	bHasGround = false;
}

FSLVehicleForces FSLVehicleDynamics::Advance(double DeltaSec, int32 SubstepCount, double GravityMs2, const FSLBodyMotion& Body, TConstArrayView<FSLWheelGround> Ground,
	const FSLVehicleControls& Controls, const FSLVehicleCondition& Condition, const FSLVehicleSpec& Spec)
{
	if (!ensureMsgf(Wheels.Num() == Spec.Wheels.Num() && Ground.Num() == Spec.Wheels.Num(), TEXT("Reset fehlt oder die Zahl der Raeder passt nicht")) || DeltaSec <= 0.0)
	{
		return FSLVehicleForces();
	}

	FStep Step{ Spec, Controls, Condition, Ground, DeltaSec, GravityMs2, Body };
	UpdateControls(Step);
	SteerWheels(Step);
	FindEdges(Step);

	const int32 Substeps = FMath::Max(SubstepCount, 1);
	Step.DeltaSec = DeltaSec / Substeps;
	FSLVehicleForces Sum;
	for (int32 Substep = 0; Substep < Substeps; ++Substep)
	{
		Step.Forces = FSLVehicleForces();
		UpdateLoads(Step);
		for (int32 Index = 0; Index < Wheels.Num(); ++Index)
		{
			PushWheel(Index, Step);
			LimitSlip(Index, Step);
		}
		SpinWheels(Step);
		MoveBody(Step);
		Sum.ForceN += Step.Forces.ForceN;
		Sum.TorqueNm += Step.Forces.TorqueNm;
	}

	// Lage der Räder merken. Weicht sie im nächsten Schritt stark ab, war dort eine Kante.
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		Wheels[Index].TravelM = Ground[Index].bHit ? GetTravelM(Spec.Wheels[Index], Ground[Index], Step) + Wheels[Index].EdgeM : -Spec.Wheels[Index].DroopTravelM;
	}
	bHasGround = true;
	Sum.ForceN /= Substeps;
	Sum.TorqueNm /= Substeps;
	return Sum;
}

void FSLVehicleDynamics::UpdateControls(const FStep& Step)
{
	const FSLVehicleSpec& Spec = Step.Spec;
	const FSLVehicleControls& Controls = Step.Controls;
	Driveline.SetRunning(Controls.bEngineOn);
	const double ForwardMs = Step.Body.VelocityMs | Step.Body.Rotation.GetForwardVector();
	const double Wish = FMath::Clamp(Controls.Throttle, -1.0, 1.0);

	if (Wish < 0.0 && ForwardMs < TurnAroundMs)
	{
		Driveline.SetDirection(-1);
	}
	else if (Wish > 0.0 && ForwardMs > -TurnAroundMs)
	{
		Driveline.SetDirection(1);
	}

	// Gas gegen die Fahrtrichtung bremst zuerst.
	const bool bAgainst = Wish * Driveline.GetGear() < 0.0;
	double WantedBrake01 = FMath::Clamp(Controls.Brake01, 0.0, 1.0);
	if (bAgainst)
	{
		WantedBrake01 = FMath::Max(WantedBrake01, FMath::Abs(Wish));
	}
	if (FMath::Abs(Wish) < HoldThrottle01 && Step.Body.VelocityMs.SizeSquared() < FMath::Square(HoldMs))
	{
		WantedBrake01 = 1.0;
	}

	const double PedalChange = Step.DeltaSec / Spec.PedalSec;
	Throttle01 = MoveToward(Throttle01, bAgainst ? 0.0 : FMath::Abs(Wish), PedalChange);
	Brake01 = MoveToward(Brake01, WantedBrake01, PedalChange);
	Handbrake01 = MoveToward(Handbrake01, FMath::Clamp(Controls.Handbrake01, 0.0, 1.0), PedalChange);

	const double WantedSteer = FMath::Clamp(Controls.Steer, -1.0, 1.0);
	const bool bOutward = WantedSteer * Steer >= 0.0 && FMath::Abs(WantedSteer) > FMath::Abs(Steer);
	Steer = MoveToward(Steer, WantedSteer, Step.DeltaSec / (bOutward ? Spec.SteerInSec : Spec.SteerOutSec));

	double RadiusM = 0.0;
	for (const FSLWheelSpec& Wheel : Spec.Wheels)
	{
		RadiusM += Wheel.RadiusM / Spec.Wheels.Num();
	}
	Driveline.ChooseGear(Step.DeltaSec, FMath::Abs(ForwardMs) / RadiusM, Throttle01, Spec.Driveline);
}

void FSLVehicleDynamics::SteerWheels(const FStep& Step)
{
	const FSLVehicleSpec& Spec = Step.Spec;
	const double SpeedMs = Step.Body.VelocityMs | Step.Body.Rotation.GetForwardVector();
	const double InnerRad = Steer * Spec.GetMaxSteerRad(SpeedMs);
	double InnerSideM = 0.0;
	for (const FSLWheelSpec& Wheel : Spec.Wheels)
	{
		InnerSideM = FMath::Max(InnerSideM, Wheel.bSteered ? Wheel.MountM.Y * FMath::Sign(InnerRad) : 0.0);
	}

	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const FSLWheelSpec& Wheel = Spec.Wheels[Index];
		if (Wheel.bSteered)
		{
			// Das innere Rad fährt den engeren Kreis und schlägt deshalb voll ein, das äußere weniger.
			const double Tangent = FMath::Tan(FMath::Abs(InnerRad));
			const double OutwardM = InnerSideM - Wheel.MountM.Y * FMath::Sign(InnerRad);
			const double ExactRad = FMath::Atan(Spec.WheelbaseM * Tangent / (Spec.WheelbaseM + OutwardM * Tangent));
			const double WantedRad = FMath::Lerp(FMath::Abs(InnerRad), ExactRad, Spec.Ackermann01) * FMath::Sign(InnerRad);
			const double YieldRad = Spec.SteerYieldRad * Wheels[Index].ForceN.Y / Wheel.StaticLoadN;
			Wheels[Index].SteerRad = WantedRad + Step.Condition.SteerPullRad - YieldRad;
		}
	}
}

double FSLVehicleDynamics::GetTravelM(const FSLWheelSpec& Wheel, const FSLWheelGround& Ground, const FStep& Step)
{
	const FVector Mount = Step.Body.Rotation.RotateVector(Wheel.MountM) + Step.ShiftM;
	const double UpDot = FMath::Max(Step.Body.Rotation.GetUpVector() | Ground.Normal, MinUpDot);
	return (Wheel.RadiusM - ((Mount - Ground.PointM) | Ground.Normal)) / UpDot;
}

void FSLVehicleDynamics::FindEdges(const FStep& Step)
{
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		FSLWheelMotion& Wheel = Wheels[Index];
		if (!bHasGround || !Wheel.bGrounded || !Step.Ground[Index].bHit)
		{
			Wheel.EdgeM = 0.0;
			continue;
		}
		const double JumpM = GetTravelM(Step.Spec.Wheels[Index], Step.Ground[Index], Step) + Wheel.EdgeM - Wheel.TravelM;
		if (FMath::Abs(JumpM) > MinEdgeM)
		{
			Wheel.EdgeM -= JumpM;
		}
	}
}

void FSLVehicleDynamics::UpdateLoads(FStep& Step)
{
	const FVector Up = Step.Body.Rotation.GetUpVector();
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const FSLWheelSpec& Spec = Step.Spec.Wheels[Index];
		const FSLWheelGround& Ground = Step.Ground[Index];
		FSLWheelMotion& Wheel = Wheels[Index];
		const double UpDot = Up | Ground.Normal;

		const double OldEdgeM = Wheel.EdgeM;
		Wheel.EdgeM *= FMath::Exp(-(FMath::Abs(Wheel.GroundMs.X) / (Spec.RadiusM * EdgeRollShare) + 1.0 / EdgeSec) * Step.DeltaSec);
		Wheel.TravelM = Ground.bHit && UpDot > MinUpDot ? GetTravelM(Spec, Ground, Step) + Wheel.EdgeM : -Spec.DroopTravelM;
		Wheel.bGrounded = Wheel.TravelM > -Spec.DroopTravelM;
		if (!Wheel.bGrounded)
		{
			Wheel.TravelM = -Spec.DroopTravelM;
			Wheel.LoadN = 0.0;
			continue;
		}

		const FVector Mount = Step.Body.Rotation.RotateVector(Spec.MountM);
		const FVector MountMs = Step.Body.VelocityMs + (Step.Body.AngularRadS ^ Mount);
		const double TravelMs = -(MountMs | Ground.Normal) / UpDot + (Wheel.EdgeM - OldEdgeM) / Step.DeltaSec;
		const double MaxDampingN = Spec.StaticLoadN * MaxDampingFactor;
		const double DampingN = FMath::Clamp(TravelMs * (TravelMs > 0.0 ? Spec.BumpDamping : Spec.ReboundDamping), -MaxDampingN, MaxDampingN);
		const double StopN = FMath::Max(Wheel.TravelM - Spec.BumpTravelM, 0.0) * Spec.SpringNPerM * BumpStopFactor;
		Wheel.LoadN = Spec.StaticLoadN + Wheel.TravelM * Spec.SpringNPerM + DampingN + StopN;
	}

	for (const FSLAxleSpec& Axle : Step.Spec.Axles)
	{
		const double AntiRollN = (Wheels[Axle.Left].TravelM - Wheels[Axle.Right].TravelM) * Axle.AntiRollNPerM;
		Wheels[Axle.Left].LoadN += AntiRollN;
		Wheels[Axle.Right].LoadN -= AntiRollN;
	}

	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		FSLWheelMotion& Wheel = Wheels[Index];
		const double Fade01 = FMath::Clamp((Wheel.TravelM + Step.Spec.Wheels[Index].DroopTravelM) / DroopFadeM, 0.0, 1.0);
		Wheel.LoadN = Wheel.bGrounded ? FMath::Max(Wheel.LoadN, 0.0) * Fade01 / (Up | Step.Ground[Index].Normal) : 0.0;
	}
}

void FSLVehicleDynamics::PushWheel(int32 Index, FStep& Step)
{
	const FSLWheelSpec& Spec = Step.Spec.Wheels[Index];
	const FSLTireSpec& Tire = Step.Spec.Tire;
	const FSLWheelGround& Ground = Step.Ground[Index];
	FSLWheelMotion& Wheel = Wheels[Index];
	FWheelTorque& Torque = Torques[Index];
	Torque.InertiaKgM2 = Spec.InertiaKgM2;
	if (!Wheel.bGrounded)
	{
		Wheel.Slip = FVector2D::ZeroVector;
		Wheel.ForceN = FVector2D::ZeroVector;
		Wheel.SlipShare = 0.0;
		Torque.GroundNm = 0.0;
		return;
	}

	const FVector Mount = Step.Body.Rotation.RotateVector(Spec.MountM + FVector(0.0, 0.0, Wheel.TravelM));
	const FVector Contact = Mount - Ground.Normal * Spec.RadiusM;
	const FVector ContactMs = Step.Body.VelocityMs + (Step.Body.AngularRadS ^ Contact);
	const FVector Heading = Step.Body.Rotation.RotateVector(FVector(FMath::Cos(Wheel.SteerRad), FMath::Sin(Wheel.SteerRad), 0.0));
	const FVector Forward = FVector::VectorPlaneProject(Heading, Ground.Normal).GetSafeNormal();
	const FVector Right = Ground.Normal ^ Forward;
	Wheel.GroundMs = FVector2D(ContactMs | Forward, ContactMs | Right);

	const double RimMs = Wheel.SpinRadS * Spec.RadiusM;
	const double Friction = Ground.Friction * (Step.Condition.GripFactor.IsValidIndex(Index) ? Step.Condition.GripFactor[Index] : 1.0);
	Wheel.Slip = USLTireModel::AdvanceSlip(Wheel.Slip, Wheel.GroundMs, RimMs, Step.DeltaSec, Tire);
	Wheel.SlipShare = (Wheel.Slip / Tire.PeakSlip).Size();
	Wheel.ForceN = USLTireModel::GetForceN(Wheel.Slip + USLTireModel::GetDampingSlip(Wheel.GroundMs, RimMs, Tire), Wheel.LoadN, Friction, Tire) * FVector2D(1.0, Spec.SideGripFactor);

	const FVector Force = Ground.Normal * Wheel.LoadN + Forward * Wheel.ForceN.X + Right * Wheel.ForceN.Y;
	Step.Forces.ForceN += Force;
	Step.Forces.TorqueNm += Contact ^ Force;

	// Dreht das Rad schneller, zieht der Reifen sofort dagegen. Als zusätzliche Trägheit gerechnet, bleiben auch leichte Räder ruhig.
	const double GainNPerMs = USLTireModel::GetGainNPerMs(Wheel.Slip, Wheel.GroundMs, RimMs, Wheel.LoadN, Friction, Step.DeltaSec, Tire);
	Torque.InertiaKgM2 += GainNPerMs * FMath::Square(Spec.RadiusM) * Step.DeltaSec;
	Torque.GroundNm = -Wheel.ForceN.X * Spec.RadiusM;
}

void FSLVehicleDynamics::LimitSlip(int32 Index, const FStep& Step)
{
	const FSLWheelSpec& Spec = Step.Spec.Wheels[Index];
	const FSLWheelGround& Ground = Step.Ground[Index];
	FSLWheelMotion& Wheel = Wheels[Index];
	FWheelTorque& Torque = Torques[Index];
	const double RollingNm = Wheel.LoadN * Ground.RollingResistance * Spec.RadiusM;
	const double GroundMs = FMath::Abs(Wheel.GroundMs.X);
	const double Room01 = GetSlipRoom01(Wheel, Step.Spec.Tire);

	// Der eingekuppelte Motor dreht mit und braucht seinen Teil des Moments.
	const double InertiaKgM2 = Torque.InertiaKgM2 + Driveline.GetCoupledInertiaKgM2(Step.Spec.Driveline) * Spec.DriveShare;

	double PedalNm = Brake01 * Spec.BrakeNm * Step.Condition.BrakeFactor;
	Wheel.bAbsActive = false;
	if (Step.Controls.bAbs && Wheel.bGrounded && GroundMs > MinAbsMs)
	{
		const double Direction = FMath::Sign(Wheel.GroundMs.X);
		const double TargetMs = FMath::Max(FMath::Min(GroundMs * (1.0 - Step.Spec.AbsSlip * Room01), GroundMs - FreeSlideMs), 0.0);
		const double SpareRadS = Wheel.SpinRadS * Direction - TargetMs / Spec.RadiusM;
		const double LimitNm = FMath::Max(Torque.GroundNm * Direction - RollingNm + InertiaKgM2 * SpareRadS / SlipControlSec, 0.0);
		Wheel.bAbsActive = PedalNm > LimitNm;
		PedalNm = FMath::Min(PedalNm, LimitNm);
	}
	Torque.BrakeNm = PedalNm + Handbrake01 * Spec.HandbrakeNm + RollingNm;

	Torque.DriveCapNm = UE_DOUBLE_BIG_NUMBER;
	if (Step.Controls.bTractionControl)
	{
		const double Direction = Driveline.GetGear() < 0 ? -1.0 : 1.0;
		const double AlongMs = Wheel.GroundMs.X * Direction;
		const double TargetMs = FMath::Max(AlongMs / (1.0 - Step.Spec.TractionSlip * Room01), AlongMs + FreeSlideMs);
		const double SpareRadS = TargetMs / Spec.RadiusM - Wheel.SpinRadS * Direction;
		Torque.DriveCapNm = FMath::Max(-Torque.GroundNm * Direction + RollingNm + InertiaKgM2 * SpareRadS / SlipControlSec, 0.0);
	}
}

void FSLVehicleDynamics::SpinWheels(const FStep& Step)
{
	FSLDriveLoad Load;
	Load.MaxTorqueNm = 0.0;
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const double Share = Step.Spec.Wheels[Index].DriveShare;
		if (Share > 0.0)
		{
			const FWheelTorque& Torque = Torques[Index];
			const double StopNm = FMath::Abs(Wheels[Index].SpinRadS) * Torque.InertiaKgM2 / Step.DeltaSec;
			const double BrakeNm = FMath::Min(Torque.BrakeNm, StopNm) * FMath::Sign(Wheels[Index].SpinRadS);
			Load.WheelRadS += Share * Wheels[Index].SpinRadS;
			Load.Mobility += FMath::Square(Share) / Torque.InertiaKgM2;
			Load.GroundRadS2 += Share * (Torque.GroundNm - BrakeNm) / Torque.InertiaKgM2;
			Load.MaxTorqueNm = FMath::Max(Load.MaxTorqueNm, Torque.DriveCapNm / Share);
		}
	}
	const double DriveNm = Driveline.Advance(Step.DeltaSec, Throttle01, Load, Step.Condition.PowerFactor, Step.Spec.Driveline);

	TArray<double, TInlineAllocator<4>> WheelNm;
	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		// Was ein Rad nicht auf den Boden bringt, bremst die Traktionshilfe weg. So zieht das andere weiter.
		const double Nm = DriveNm * Step.Spec.Wheels[Index].DriveShare;
		const bool bPushing = Nm * Driveline.GetGear() > 0.0;
		WheelNm.Add(bPushing ? FMath::Min(FMath::Abs(Nm), Torques[Index].DriveCapNm) * FMath::Sign(Nm) : Nm);
	}
	for (const FSLAxleSpec& Axle : Step.Spec.Axles)
	{
		if (Step.Spec.Wheels[Axle.Left].DriveShare > 0.0)
		{
			const double EqualizeNm = (Wheels[Axle.Left].SpinRadS - Wheels[Axle.Right].SpinRadS) * Torques[Axle.Left].InertiaKgM2 / (2.0 * Step.DeltaSec);
			const double LockNm = FMath::Clamp(EqualizeNm, -Step.Spec.Driveline.DiffLockNm, Step.Spec.Driveline.DiffLockNm);
			WheelNm[Axle.Left] -= LockNm;
			WheelNm[Axle.Right] += LockNm;
		}
	}

	for (int32 Index = 0; Index < Wheels.Num(); ++Index)
	{
		const FWheelTorque& Torque = Torques[Index];
		FSLWheelMotion& Wheel = Wheels[Index];
		const double FreeRadS = Wheel.SpinRadS + (WheelNm[Index] + Torque.GroundNm) * Step.DeltaSec / Torque.InertiaKgM2;

		// Bremsen und Rollwiderstand halten ein Rad an, drehen es aber nie rückwärts.
		Wheel.SpinRadS = MoveToward(FreeRadS, 0.0, Torque.BrakeNm * Step.DeltaSec / Torque.InertiaKgM2);
		Wheel.SpinRad = FMath::Fmod(Wheel.SpinRad + Wheel.SpinRadS * Step.DeltaSec + UE_DOUBLE_TWO_PI, UE_DOUBLE_TWO_PI);
	}
}

void FSLVehicleDynamics::MoveBody(FStep& Step) const
{
	const FSLVehicleSpec& Spec = Step.Spec;
	FSLBodyMotion& Body = Step.Body;

	const FVector AirMs = Body.Rotation.UnrotateVector(Body.VelocityMs - Step.Controls.WindMs);
	const FVector AreaM2(Spec.DragAreaM2, Spec.SideDragAreaM2, Spec.SideDragAreaM2);
	Step.Forces.ForceN -= Body.Rotation.RotateVector(AirMs * AreaM2) * (0.5 * SLVehicleUnits::AirDensityKgM3 * AirMs.Size());

	Body.VelocityMs += (Step.Forces.ForceN / Spec.MassKg - FVector(0.0, 0.0, Step.GravityMs2)) * Step.DeltaSec;
	const FVector TurnRadS2 = Body.Rotation.UnrotateVector(Step.Forces.TorqueNm) / Spec.InertiaKgM2;
	Body.AngularRadS += Body.Rotation.RotateVector(TurnRadS2) * Step.DeltaSec;
	Step.ShiftM += Body.VelocityMs * Step.DeltaSec;
	Body.Rotation = FQuat::MakeFromRotationVector(Body.AngularRadS * Step.DeltaSec) * Body.Rotation;
}
