#include "SLLegMath.h"

namespace
{
	/** Ein ganz gestrecktes Bein zittert, weil das Knie dann keine eindeutige Richtung hat. */
	constexpr double MaxStretch01 = 0.999;
}

FSLLegMath::FPose FSLLegMath::Solve(const FVector& Hip, const FVector& AnkleTarget, const FVector& KneeDirection, double ThighCm, double ShinCm)
{
	const FVector ToAnkle = AnkleTarget - Hip;
	const FVector Along = ToAnkle.GetSafeNormal(UE_SMALL_NUMBER, FVector::DownVector);
	const double LengthCm = FMath::Clamp(ToAnkle.Size(), FMath::Abs(ThighCm - ShinCm) + 0.1, (ThighCm + ShinCm) * MaxStretch01);

	// Anteil von KneeDirection, der senkrecht auf der Linie von der Hüfte zum Knöchel steht.
	FVector Forward = FVector::VectorPlaneProject(KneeDirection, Along);
	if (!Forward.Normalize())
	{
		Forward = FVector::VectorPlaneProject(FVector::ForwardVector, Along).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
	}

	// Kosinussatz im Dreieck Hüfte, Knie, Knöchel
	const double AlongCm = (FMath::Square(ThighCm) - FMath::Square(ShinCm) + FMath::Square(LengthCm)) / (2.0 * LengthCm);
	const double SideCm = FMath::Sqrt(FMath::Max(0.0, FMath::Square(ThighCm) - FMath::Square(AlongCm)));

	FPose Pose;
	Pose.Knee = Hip + Along * AlongCm + Forward * SideCm;
	Pose.Ankle = Hip + Along * LengthCm;
	return Pose;
}

double FSLLegMath::GetMaxHipHeightCm(const FVector& Hip, const FVector& Ankle, double ThighCm, double ShinCm)
{
	const double ReachCm = (ThighCm + ShinCm) * MaxStretch01;
	return Ankle.Z + FMath::Sqrt(FMath::Max(0.0, FMath::Square(ReachCm) - FVector::DistSquared2D(Hip, Ankle)));
}
