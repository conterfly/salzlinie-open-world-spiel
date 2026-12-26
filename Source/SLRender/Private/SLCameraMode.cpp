#include "SLCameraMode.h"

#include "SLCameraMath.h"
#include "SLCameraOptions.h"

namespace
{
	constexpr double GravityCmPerSec2 = 981.0;
	constexpr double KmhPerCmPerSec = 0.036;

	/** Kritisch gedämpfte Feder zum Ziel 0. Liefert den neuen Abstand und führt die Geschwindigkeit fort. */
	double UpdateSpring(double DeltaTime, double TimeSec, double Offset, double& Speed)
	{
		const double Push = Speed + Offset / TimeSec;
		const double Fade = FMath::Exp(-DeltaTime / TimeSec);
		Speed = (Speed - Push * DeltaTime / TimeSec) * Fade;
		return (Offset + Push * DeltaTime) * Fade;
	}
}

FSLCameraPose USLCameraMode::Update(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const
{
	if (!State.bStarted)
	{
		State = FSLCameraModeState();
		State.bStarted = true;
		State.CenterZ = Target.Center.Z;
		State.HeadingYawDeg = Target.Heading.Yaw;
		State.VelocityCmPerSec = Target.VelocityCmPerSec;
	}

	const FRotator Look = UpdateLook(DeltaTime, Target, State);
	UpdateRoll(DeltaTime, Target, State);
	State.VelocityCmPerSec += (Target.VelocityCmPerSec - State.VelocityCmPerSec) * FSLCameraMath::GetFollowShare01(DeltaTime, Values.LagSec);
	State.CenterZ += (Target.Center.Z - State.CenterZ) * FSLCameraMath::GetFollowShare01(DeltaTime, Values.HeightLagSec);

	FSLCameraPose Pose;
	Pose.Pivot = FVector(Target.Center.X, Target.Center.Y, State.CenterZ + Values.HeightCm);
	Pose.ShoulderCm = Values.ShoulderCm;
	Pose.DistanceCm = Values.DistanceCm;
	Pose.Rotation = FRotator(Look.Pitch, Look.Yaw, FSLCameraOptions::IsRollOn() ? State.RollDeg : 0.0);

	const double SpeedShare01 = FSLCameraOptions::IsSpeedFovOn() ? FMath::Clamp(State.VelocityCmPerSec.Size() * KmhPerCmPerSec / Values.FastSpeedKmh, 0.0, 1.0) : 0.0;
	Pose.FovDeg = FMath::Lerp(static_cast<double>(Values.FovDeg), static_cast<double>(Values.FastFovDeg), SpeedShare01);
	return Pose;
}

FRotator USLCameraMode::UpdateLook(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const
{
	double Yaw = Target.Look.Yaw;
	double Pitch = FMath::Clamp(Target.Look.Pitch, static_cast<double>(Values.MinPitchDeg), static_cast<double>(Values.MaxPitchDeg));

	if (Values.LagSec > 0.0f)
	{
		// Der Blick dreht sich mit dem Auto, nur später. Eine Abweichung, die der Spieler eingestellt hat, bleibt dabei erhalten.
		const double TurnDeg = FMath::FindDeltaAngleDegrees(State.HeadingYawDeg, Target.Heading.Yaw) * FSLCameraMath::GetFollowShare01(DeltaTime, Values.LagSec);
		State.HeadingYawDeg = FRotator::NormalizeAxis(State.HeadingYawDeg + TurnDeg);
		Yaw += TurnDeg;
	}

	if (Values.RecenterDelaySec > 0.0f && Target.LookIdleSec >= Values.RecenterDelaySec)
	{
		// Ohne Nachlauf gibt es keine nachgeführte Richtung, dann zählt die der Figur.
		const double BehindYaw = Values.LagSec > 0.0f ? State.HeadingYawDeg : Target.Heading.Yaw;
		Yaw = BehindYaw + UpdateSpring(DeltaTime, Values.RecenterSec, FMath::FindDeltaAngleDegrees(BehindYaw, Yaw), State.RecenterYawSpeed);
		Pitch = Values.RecenterPitchDeg + UpdateSpring(DeltaTime, Values.RecenterSec, Pitch - Values.RecenterPitchDeg, State.RecenterPitchSpeed);
	}
	else
	{
		State.RecenterYawSpeed = 0.0;
		State.RecenterPitchSpeed = 0.0;
	}
	return FRotator(Pitch, FRotator::NormalizeAxis(Yaw), 0.0);
}

void USLCameraMode::UpdateRoll(double DeltaTime, const FSLCameraTarget& Target, FSLCameraModeState& State) const
{
	if (Values.MaxRollDeg <= 0.0f || Values.LagSec <= 0.0f)
	{
		State.RollDeg = 0.0;
		return;
	}
	// Abstand zum nachlaufenden Tempo geteilt durch die Nachlaufzeit ist die geglättete Beschleunigung.
	const FVector Acceleration = (Target.VelocityCmPerSec - State.VelocityCmPerSec) / Values.LagSec;
	const FVector Right = FRotationMatrix(FRotator(0.0, Target.Heading.Yaw, 0.0)).GetScaledAxis(EAxis::Y);
	const double WantedDeg = FMath::Clamp(FVector::DotProduct(Acceleration, Right) / GravityCmPerSec2, -1.0, 1.0) * Values.MaxRollDeg;
	// Ein zweites Mal glätten, sonst kippt das Bild bei einem Aufprall mit einem Ruck.
	State.RollDeg += (WantedDeg - State.RollDeg) * FSLCameraMath::GetFollowShare01(DeltaTime, Values.LagSec);
}
