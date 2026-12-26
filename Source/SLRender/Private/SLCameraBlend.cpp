#include "SLCameraBlend.h"

FSLCameraBlend::FValues FSLCameraBlend::GetDifference(const FSLCameraPose& From, const FSLCameraPose& To)
{
	FValues Values;
	Values[0] = From.Pivot.X - To.Pivot.X;
	Values[1] = From.Pivot.Y - To.Pivot.Y;
	Values[2] = From.Pivot.Z - To.Pivot.Z;
	Values[3] = From.ShoulderCm - To.ShoulderCm;
	Values[4] = From.DistanceCm - To.DistanceCm;
	// Kürzester Weg, auch über 180 Grad hinweg
	Values[5] = FMath::FindDeltaAngleDegrees(To.Rotation.Pitch, From.Rotation.Pitch);
	Values[6] = FMath::FindDeltaAngleDegrees(To.Rotation.Yaw, From.Rotation.Yaw);
	Values[7] = FMath::FindDeltaAngleDegrees(To.Rotation.Roll, From.Rotation.Roll);
	Values[8] = From.FovDeg - To.FovDeg;
	return Values;
}

void FSLCameraBlend::Start(const FSLCameraPose& From, const FSLCameraPose& To, double Seconds)
{
	const bool bWasRunning = IsRunning();
	const double Time01 = bWasRunning ? ElapsedSec / DurationSec : 0.0;
	const FValues NewOffset = GetDifference(From, To);
	for (int32 Index = 0; Index < NewOffset.Num(); ++Index)
	{
		// Ableitung der Kurve aus Apply
		Speed[Index] = bWasRunning
			? Offset[Index] * 6.0 * Time01 * (Time01 - 1.0) / DurationSec + Speed[Index] * (3.0 * Time01 - 1.0) * (Time01 - 1.0)
			: 0.0;
	}
	Offset = NewOffset;
	DurationSec = Seconds;
	ElapsedSec = 0.0;
}

FSLCameraPose FSLCameraBlend::Apply(const FSLCameraPose& To) const
{
	if (!IsRunning())
	{
		return To;
	}
	// Kubische Kurve: beginnt mit Offset und Speed, endet bei 0 und steht dort still.
	const double Time01 = ElapsedSec / DurationSec;
	const double Rest01 = 1.0 - Time01;
	const double OffsetShare = Rest01 * Rest01 * (1.0 + 2.0 * Time01);
	const double SpeedShareSec = Rest01 * Rest01 * ElapsedSec;
	FValues Rest;
	for (int32 Index = 0; Index < Rest.Num(); ++Index)
	{
		Rest[Index] = Offset[Index] * OffsetShare + Speed[Index] * SpeedShareSec;
	}

	FSLCameraPose Pose = To;
	Pose.Pivot += FVector(Rest[0], Rest[1], Rest[2]);
	Pose.ShoulderCm += Rest[3];
	Pose.DistanceCm = FMath::Max(Pose.DistanceCm + Rest[4], 0.0);
	Pose.Rotation = FRotator(To.Rotation.Pitch + Rest[5], To.Rotation.Yaw + Rest[6], To.Rotation.Roll + Rest[7]).GetNormalized();
	Pose.FovDeg += Rest[8];
	return Pose;
}

double FSLCameraBlend::GetWeight01() const
{
	if (!IsRunning())
	{
		return 1.0;
	}
	const double Time01 = ElapsedSec / DurationSec;
	return Time01 * Time01 * (3.0 - 2.0 * Time01);
}
