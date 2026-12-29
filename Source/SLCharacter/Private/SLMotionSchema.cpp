#include "SLMotionSchema.h"

#include "SLMotionClips.h"

namespace
{
	/** Merkmale, die dieselbe Größe messen, teilen sich eine Streuung. Sonst zählte der seltene Schritt zur Seite so viel wie das Gehen. */
	struct FGroup
	{
		int32 First;
		int32 Num;
		float USLMotionSchema::* Factor;
	};

	const FGroup Groups[] = {
		{ FSLMotionFeatures::FutureStart, 2, &USLMotionSchema::PathFactor },
		{ FSLMotionFeatures::FutureStart + 2, 2, &USLMotionSchema::PathFactor },
		{ FSLMotionFeatures::FutureStart + 4, 2, &USLMotionSchema::PathFactor },
		{ FSLMotionFeatures::DirectionStart, 2, &USLMotionSchema::DirectionFactor },
		{ FSLMotionFeatures::DirectionStart + 2, 2, &USLMotionSchema::DirectionFactor },
		{ FSLMotionFeatures::DirectionStart + 4, 2, &USLMotionSchema::DirectionFactor },
		{ FSLMotionFeatures::PastStart, 2, &USLMotionSchema::PastFactor },
		{ FSLMotionFeatures::FootStart, 6, &USLMotionSchema::FootPlaceFactor },
		{ FSLMotionFeatures::FootVelocityStart, 6, &USLMotionSchema::FootSpeedFactor },
		{ FSLMotionFeatures::VelocityStart, 2, &USLMotionSchema::BodySpeedFactor },
	};

	FVector2D Rotate(const FVector2D& Vector, double Cos, double Sin)
	{
		return FVector2D(Vector.X * Cos - Vector.Y * Sin, Vector.X * Sin + Vector.Y * Cos);
	}
}

FSLMotionFeatures USLMotionSchema::Extract(const USLMotionClips& Clips, const FSLMotionPlace& Place)
{
	using FRoot = USLMotionClips::FRoot;
	const FRoot Now = Clips.GetRoot(Place);
	const double Cos = FMath::Cos(Now.YawRad);
	const double Sin = FMath::Sin(Now.YawRad);
	const auto GetLater = [&Place](double Frames)
	{
		FSLMotionPlace Later = Place;
		Later.Frame += Frames;
		return Later;
	};
	const auto ToLocal = [&Now, Cos, Sin](const FVector2D& LocationCm)
	{
		return Rotate(LocationCm - Now.LocationCm, Cos, -Sin);
	};

	FSLMotionFeatures Features;
	float* const Values = Features.Values;
	constexpr double StepFrames = FSLMotionFeatures::StepSec * USLMotionClips::Fps;
	for (int32 Index = 0; Index < FSLMotionFeatures::FutureCount; ++Index)
	{
		const FRoot Root = Clips.GetRoot(GetLater(StepFrames * (Index + 1)));
		const FVector2D Location = ToLocal(Root.LocationCm);
		Values[FSLMotionFeatures::FutureStart + 2 * Index] = static_cast<float>(Location.X);
		Values[FSLMotionFeatures::FutureStart + 2 * Index + 1] = static_cast<float>(Location.Y);
		Values[FSLMotionFeatures::DirectionStart + 2 * Index] = static_cast<float>(FMath::Cos(Root.YawRad - Now.YawRad));
		Values[FSLMotionFeatures::DirectionStart + 2 * Index + 1] = static_cast<float>(FMath::Sin(Root.YawRad - Now.YawRad));
	}
	const FVector2D Past = ToLocal(Clips.GetRoot(GetLater(-StepFrames)).LocationCm);
	Values[FSLMotionFeatures::PastStart] = static_cast<float>(Past.X);
	Values[FSLMotionFeatures::PastStart + 1] = static_cast<float>(Past.Y);

	// Ballen in drei Bildern, daraus Ort und Tempo
	const auto GetBalls = [&Clips, &ToLocal](const FSLMotionPlace& Where, FVector (&OutBalls)[FSLMotionSkeleton::SideCount])
	{
		FSLMotionPose Pose;
		Clips.GetPose(Where, Pose);
		const FSLMotionGlobals Globals = FSLMotionSkeleton::ToGlobals(Pose);
		const FRoot Root = Clips.GetRoot(Where);
		for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
		{
			const FVector& Ball = Globals.Location[FSLMotionSkeleton::GetSide(ESLMotionJoint::BallL, Side)];
			const FVector2D World = Root.LocationCm + Rotate(FVector2D(Ball.X, Ball.Y), FMath::Cos(Root.YawRad), FMath::Sin(Root.YawRad));
			OutBalls[Side] = FVector(ToLocal(World), Ball.Z);
		}
	};
	FVector Before[FSLMotionSkeleton::SideCount];
	FVector After[FSLMotionSkeleton::SideCount];
	GetBalls(GetLater(-0.5), Before);
	GetBalls(GetLater(0.5), After);
	for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
	{
		const FVector Ball = (Before[Side] + After[Side]) / 2.0;
		const FVector Velocity = (After[Side] - Before[Side]) * USLMotionClips::Fps;
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			Values[FSLMotionFeatures::FootStart + 3 * Side + Axis] = static_cast<float>(Ball[Axis]);
			Values[FSLMotionFeatures::FootVelocityStart + 3 * Side + Axis] = static_cast<float>(Velocity[Axis]);
		}
	}
	const FVector2D Velocity = Clips.GetVelocityCmPerSec(Place);
	Values[FSLMotionFeatures::VelocityStart] = static_cast<float>(Velocity.X);
	Values[FSLMotionFeatures::VelocityStart + 1] = static_cast<float>(Velocity.Y);
	return Features;
}

void USLMotionSchema::Fit(const USLMotionClips& Clips)
{
	double Sums[FSLMotionFeatures::Count] = {};
	double Squares[FSLMotionFeatures::Count] = {};
	int64 Count = 0;
	// Jedes vierte Bild genügt, Nachbarn sind fast gleich.
	constexpr int32 Stride = 4;
	for (int32 Clip = 0; Clip < Clips.Clips.Num(); ++Clip)
	{
		for (int32 Frame = 0; Frame < Clips.Clips[Clip].FrameNum; Frame += Stride)
		{
			const FSLMotionFeatures Features = Extract(Clips, { Clip, static_cast<double>(Frame), false });
			for (int32 Index = 0; Index < FSLMotionFeatures::Count; ++Index)
			{
				Sums[Index] += Features.Values[Index];
				Squares[Index] += FMath::Square(static_cast<double>(Features.Values[Index]));
			}
			++Count;
		}
	}
	Mean.SetNumZeroed(FSLMotionFeatures::Count);
	Scale.SetNumZeroed(FSLMotionFeatures::Count);
	if (Count == 0)
	{
		return;
	}
	for (const FGroup& Group : Groups)
	{
		double Variance = 0.0;
		for (int32 Index = Group.First; Index < Group.First + Group.Num; ++Index)
		{
			Mean[Index] = static_cast<float>(Sums[Index] / Count);
			Variance += Squares[Index] / Count - FMath::Square(Sums[Index] / Count);
		}
		const double Spread = FMath::Sqrt(FMath::Max(UE_SMALL_NUMBER, Variance / Group.Num));
		for (int32 Index = Group.First; Index < Group.First + Group.Num; ++Index)
		{
			Scale[Index] = static_cast<float>(this->*Group.Factor / Spread);
		}
	}
}

void USLMotionSchema::Normalize(FSLMotionFeatures& Features) const
{
	for (int32 Index = 0; Index < FSLMotionFeatures::Count; ++Index)
	{
		Features.Values[Index] = (Features.Values[Index] - Mean[Index]) * Scale[Index];
	}
}
