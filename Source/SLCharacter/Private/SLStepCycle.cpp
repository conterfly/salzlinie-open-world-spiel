#include "SLStepCycle.h"

namespace
{
	/** Darunter steht die Figur und setzt nur noch einzelne Schritte. */
	constexpr double MinSpeedCmPerSec = 15.0;

	/** Länge eines Doppelschritts: Grundmaß plus Zuwachs je cm/s. Gehen 1,1 m, Joggen 2,2 m, Sprint 3,7 m. */
	constexpr double StrideBaseCm = 40.0;
	constexpr double StridePerSpeedSec = 0.5;

	/** Weg des Körpers, während ein Fuß steht. Länger reicht ein Bein nicht. */
	constexpr double StanceBaseCm = 58.0;
	constexpr double StancePerSpeedSec = 0.02;
	constexpr double MaxStanceShare01 = 0.6;

	/** So hoch schwingt der Fuß: Grundmaß plus Zuwachs je cm/s. */
	constexpr double LiftBaseCm = 6.0;
	constexpr double LiftPerSpeedSec = 0.02;

	/** Seitlicher Abstand jedes Fußes von der Mitte. */
	constexpr double FootSideCm = 9.0;

	/** Im Stand: Dauer eines Schritts und ab wann er nötig ist. */
	constexpr double StandStepSec = 0.3;
	constexpr double StandStepCm = 10.0;
	constexpr double StandStepDeg = 40.0;

	/** In der Luft: Zeitkonstante, mit der die Füße unter den Körper kommen. */
	constexpr double AirSec = 0.08;

	double GetFraction(double Value)
	{
		return Value - FMath::FloorToDouble(Value);
	}
}

FVector FSLStepCycle::GetRestLocation(const FSLStepInput& Input, int32 Index)
{
	const double SideCm = Index == 0 ? -FootSideCm : FootSideCm;
	return Input.Location + FRotator(0.0, Input.YawDeg, 0.0).RotateVector(FVector(0.0, SideCm, 0.0));
}

void FSLStepCycle::Reset(const FSLStepInput& Input)
{
	Phase01 = 0.0;
	bWasMoving = false;
	for (int32 Index = 0; Index < FootCount; ++Index)
	{
		FFoot& Foot = Feet[Index];
		Foot = FFoot();
		Foot.Step.Location = GetRestLocation(Input, Index);
		Foot.Step.YawDeg = Input.YawDeg;
		Foot.Step.bPlanted = true;
	}
}

void FSLStepCycle::LiftOff(FFoot& Foot, double FootPhase01)
{
	Foot.StartLocation = Foot.Step.Location;
	Foot.StartYawDeg = Foot.Step.YawDeg;
	Foot.StartLiftCm = Foot.Step.LiftCm;
	Foot.StartPhase01 = FootPhase01;
	Foot.Swing01 = 0.0;
	Foot.Step.bPlanted = false;
}

void FSLStepCycle::Swing(FFoot& Foot, const FVector& Target, double YawDeg, double LiftCm)
{
	// Weich los und weich an, damit der Fuß beim Aufsetzen nicht rutscht.
	const double Share01 = FMath::SmoothStep(0.0, 1.0, Foot.Swing01);
	Foot.Step.Location = FMath::Lerp(Foot.StartLocation, Target, Share01);
	Foot.Step.YawDeg = FRotator::NormalizeAxis(Foot.StartYawDeg + FMath::FindDeltaAngleDegrees(Foot.StartYawDeg, YawDeg) * Share01);
	Foot.Step.LiftCm = LiftCm * FMath::Sin(UE_DOUBLE_PI * Foot.Swing01) + Foot.StartLiftCm * (1.0 - Share01);
	if (Foot.Swing01 >= 1.0)
	{
		Foot.Step.LiftCm = 0.0;
		Foot.Step.bPlanted = true;
	}
}

void FSLStepCycle::Advance(double DeltaTime, const FSLStepInput& Input)
{
	for (FFoot& Foot : Feet)
	{
		Foot.Step.Location += Input.BaseStep;
		Foot.StartLocation += Input.BaseStep;
	}

	const double SpeedCmPerSec = Input.VelocityCmPerSec.Size2D();
	const bool bMoving = !Input.bInAir && SpeedCmPerSec >= MinSpeedCmPerSec;
	if (Input.bInAir)
	{
		AdvanceInAir(Input, DeltaTime);
	}
	else if (bMoving)
	{
		AdvanceMoving(Input, SpeedCmPerSec, DeltaTime);
	}
	else
	{
		AdvanceStanding(Input, DeltaTime);
	}
	bWasMoving = bMoving;
}

void FSLStepCycle::StartMoving(const FVector& Direction, double Stance01)
{
	// Ein schwingender Fuß schwingt weiter, sonst macht der hintere den ersten Schritt.
	const bool bLeftBehind = FVector::DotProduct(Feet[0].Step.Location - Feet[1].Step.Location, Direction) <= 0.0;
	const bool bLeftFirst = Feet[0].Step.bPlanted == Feet[1].Step.bPlanted ? bLeftBehind : !Feet[0].Step.bPlanted;
	Phase01 = GetFraction(Stance01 + (bLeftFirst ? 0.0 : 0.5));
	for (int32 Index = 0; Index < FootCount; ++Index)
	{
		FFoot& Foot = Feet[Index];
		const bool bIsFirst = (Index == 0) == bLeftFirst;
		Foot.LastPhase01 = bIsFirst ? Stance01 : GetFraction(Stance01 + 0.5);
		// Ein Fuß in der Luft wird nie auf den Boden gesetzt, das wäre ein sichtbarer Ruck.
		if (bIsFirst || !Foot.Step.bPlanted || Foot.LastPhase01 >= Stance01)
		{
			LiftOff(Foot, Foot.LastPhase01);
		}
	}
}

void FSLStepCycle::AdvanceMoving(const FSLStepInput& Input, double SpeedCmPerSec, double DeltaTime)
{
	const double StrideCm = StrideBaseCm + StridePerSpeedSec * SpeedCmPerSec;
	const double StanceCm = FMath::Min(StanceBaseCm + StancePerSpeedSec * SpeedCmPerSec, MaxStanceShare01 * StrideCm);
	const double Stance01 = StanceCm / StrideCm;
	const FVector Direction = Input.VelocityCmPerSec.GetSafeNormal2D();
	if (!bWasMoving)
	{
		StartMoving(Direction, Stance01);
	}
	// Der Schritt hängt am Weg, nicht an der Zeit. So bleibt ein stehender Fuß immer in Reichweite.
	Phase01 = GetFraction(Phase01 + SpeedCmPerSec * DeltaTime / StrideCm);

	for (int32 Index = 0; Index < FootCount; ++Index)
	{
		FFoot& Foot = Feet[Index];
		const double FootPhase01 = GetFraction(Phase01 + 0.5 * Index);
		const bool bNewStep = FootPhase01 < Foot.LastPhase01;
		Foot.LastPhase01 = FootPhase01;
		if (Foot.Step.bPlanted)
		{
			if (FootPhase01 < Stance01)
			{
				continue;
			}
			LiftOff(Foot, FootPhase01);
		}
		Foot.Swing01 = bNewStep ? 1.0 : FMath::Clamp((FootPhase01 - Foot.StartPhase01) / (1.0 - Foot.StartPhase01), 0.0, 1.0);

		// Der Fuß landet einen halben Standweg vor dem Körper, und zwar dort, wo der Körper beim Aufsetzen ist.
		const double RestWayCm = ((bNewStep ? 0.0 : 1.0) - FootPhase01) * StrideCm;
		const FVector Target = GetRestLocation(Input, Index) + Direction * (RestWayCm + StanceCm / 2.0);
		Swing(Foot, Target, Input.YawDeg, LiftBaseCm + LiftPerSpeedSec * SpeedCmPerSec);
	}
}

void FSLStepCycle::AdvanceStanding(const FSLStepInput& Input, double DeltaTime)
{
	for (int32 Index = 0; Index < FootCount; ++Index)
	{
		FFoot& Foot = Feet[Index];
		const FVector Rest = GetRestLocation(Input, Index);
		if (bWasMoving && !Foot.Step.bPlanted)
		{
			// Das Ziel liegt jetzt woanders, der Schwung beginnt neu.
			LiftOff(Foot, 0.0);
		}
		if (Foot.Step.bPlanted)
		{
			const bool bIsOff = FVector::DistSquared2D(Foot.Step.Location, Rest) > FMath::Square(StandStepCm)
				|| FMath::Abs(FMath::FindDeltaAngleDegrees(Foot.Step.YawDeg, Input.YawDeg)) > StandStepDeg;
			// Nie beide Füße zugleich
			if (!bIsOff || !Feet[1 - Index].Step.bPlanted)
			{
				continue;
			}
			LiftOff(Foot, 0.0);
		}
		Foot.Swing01 = FMath::Min(1.0, Foot.Swing01 + DeltaTime / StandStepSec);
		Swing(Foot, Rest, Input.YawDeg, LiftBaseCm);
	}
}

void FSLStepCycle::AdvanceInAir(const FSLStepInput& Input, double DeltaTime)
{
	const double Follow01 = 1.0 - FMath::Exp(-DeltaTime / AirSec);
	const FVector BodyStep = Input.VelocityCmPerSec * DeltaTime;
	for (int32 Index = 0; Index < FootCount; ++Index)
	{
		FFoot& Foot = Feet[Index];
		Foot.Step.Location += FVector(BodyStep.X, BodyStep.Y, 0.0);
		Foot.Step.Location = FMath::Lerp(Foot.Step.Location, GetRestLocation(Input, Index), Follow01);
		Foot.Step.YawDeg = Input.YawDeg;
		Foot.Step.LiftCm *= 1.0 - Follow01;
		Foot.Step.bPlanted = false;
		// Nach der Landung setzt der Fuß von hier aus auf.
		LiftOff(Foot, 0.0);
	}
}
