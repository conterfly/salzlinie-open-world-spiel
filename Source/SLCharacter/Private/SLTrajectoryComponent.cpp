#include "SLTrajectoryComponent.h"

#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perf/SLTimingScope.h"
#include "SLCharacterCsv.h"
#include "SLFootIKComponent.h"

void FSLTrajectory::Reset(const FVector& LocationCm, double YawDeg)
{
	for (int32 Index = 0; Index <= StepCount; ++Index)
	{
		Past[Index].LocationCm = Future[Index].LocationCm = FVector2D(LocationCm);
		Past[Index].YawDeg = Future[Index].YawDeg = YawDeg;
	}
	GoalCmPerSec = FVector2D::ZeroVector;
}

FSLTrajectory::FSample FSLTrajectory::Get(double Sec) const
{
	const FSample* const Samples = Sec < 0.0 ? Past : Future;
	const double Place = FMath::Min(FMath::Abs(Sec) / StepSec, static_cast<double>(StepCount));
	const int32 First = FMath::Min(static_cast<int32>(Place), StepCount - 1);
	FSample Result;
	Result.LocationCm = FMath::Lerp(Samples[First].LocationCm, Samples[First + 1].LocationCm, Place - First);
	Result.YawDeg = FMath::Lerp(Samples[First].YawDeg, Samples[First + 1].YawDeg, Place - First);
	return Result;
}

void USLTrajectoryComponent::Remember(double DeltaTime, const FVector& LocationCm, double YawDeg, const FVector& BaseStepCm)
{
	if (!bStarted || FVector2D::Distance(FVector2D(LocationCm), Trajectory.Past[0].LocationCm) > FSLFootPlacement::TeleportCm)
	{
		Trajectory.Reset(LocationCm, YawDeg);
		SinceSampleSec = 0.0;
		bStarted = true;
	}
	SinceSampleSec += DeltaTime;
	const int32 NewCount = FMath::Min(static_cast<int32>(SinceSampleSec / FSLTrajectory::StepSec), FSLTrajectory::StepCount);
	SinceSampleSec -= NewCount * FSLTrajectory::StepSec;
	const FSLTrajectory::FSample Last = Trajectory.Past[0];
	if (NewCount > 0)
	{
		for (int32 Index = FSLTrajectory::StepCount; Index > NewCount; --Index)
		{
			Trajectory.Past[Index] = Trajectory.Past[Index - NewCount];
		}
	}
	FSLTrajectory::FSample Now;
	Now.LocationCm = FVector2D(LocationCm);
	Now.YawDeg = Last.YawDeg + FMath::FindDeltaAngleDegrees(Last.YawDeg, YawDeg);
	for (int32 Index = 1; Index <= NewCount; ++Index)
	{
		// Bei wenigen Bildern je Sekunde entstehen mehrere Einträge auf einmal.
		const double Back01 = static_cast<double>(Index) / (NewCount + 1);
		Trajectory.Past[Index].LocationCm = FMath::Lerp(Now.LocationCm, Last.LocationCm, Back01);
		Trajectory.Past[Index].YawDeg = FMath::Lerp(Now.YawDeg, Last.YawDeg, Back01);
	}
	Trajectory.Past[0] = Now;
	for (int32 Index = 1; Index <= FSLTrajectory::StepCount; ++Index)
	{
		// Fährt der Boden, z. B. ein Zug, zählt nur der Weg über ihn.
		Trajectory.Past[Index].LocationCm += FVector2D(BaseStepCm);
	}
}

void USLTrajectoryComponent::Advance(double DeltaTime)
{
	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* const Movement = Character != nullptr ? Character->GetCharacterMovement() : nullptr;
	if (Movement == nullptr || DeltaTime <= 0.0)
	{
		return;
	}
	SL_TIMING_SCOPE(SLCharacter, Trajectory, Animation);
	const double YawDeg = Character->GetActorRotation().Yaw;
	Remember(DeltaTime, Movement->GetActorFeetLocation(), YawDeg, Movement->GetImpartedMovementBaseVelocity() * DeltaTime);

	// Dieselbe Rechnung wie UCharacterMovementComponent auf ebenem Boden, nur ohne Hindernisse.
	const FVector2D Wish = FVector2D(Movement->GetCurrentAcceleration()).GetSafeNormal();
	const bool bWantsToMove = !Wish.IsZero();
	const double MaxSpeed = Movement->GetMaxSpeed();
	const double BrakingStep = Movement->GetMaxBrakingDeceleration() * FSLTrajectory::StepSec;
	const double TurnStepDeg = FMath::Abs(Movement->RotationRate.Yaw) * FSLTrajectory::StepSec;
	const double WishYawDeg = bWantsToMove && Movement->bOrientRotationToMovement ? FMath::RadiansToDegrees(FMath::Atan2(Wish.Y, Wish.X)) : YawDeg;
	FVector2D Velocity(Movement->Velocity);
	FSLTrajectory::FSample Sample = Trajectory.Past[0];
	Trajectory.Future[0] = Sample;
	for (int32 Index = 1; Index <= FSLTrajectory::StepCount; ++Index)
	{
		const double Speed = Velocity.Size();
		if (!bWantsToMove || Speed > MaxSpeed)
		{
			Velocity = Speed > BrakingStep ? Velocity * (1.0 - BrakingStep / Speed) : FVector2D::ZeroVector;
		}
		if (bWantsToMove)
		{
			const double Turn01 = FMath::Min(Movement->GroundFriction * FSLTrajectory::StepSec, 1.0);
			Velocity += (Wish * Velocity.Size() - Velocity) * Turn01 + Wish * (Movement->GetMaxAcceleration() * FSLTrajectory::StepSec);
			const double NewSpeed = Velocity.Size();
			const double LimitSpeed = FMath::Max(MaxSpeed, Speed - BrakingStep);
			Velocity *= NewSpeed > LimitSpeed ? LimitSpeed / NewSpeed : 1.0;
		}
		Sample.LocationCm += Velocity * FSLTrajectory::StepSec;
		Sample.YawDeg += FMath::Clamp(FMath::FindDeltaAngleDegrees(Sample.YawDeg, WishYawDeg), -TurnStepDeg, TurnStepDeg);
		Trajectory.Future[Index] = Sample;
	}
	Trajectory.GoalCmPerSec = Velocity;
}
