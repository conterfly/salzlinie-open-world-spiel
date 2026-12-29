#include "SLMotionClips.h"

#include "Algo/BinarySearch.h"
#include "Serialization/Archive.h"
#include "SLLog.h"

namespace
{
	/** Größte Zahl, die neben der weggelassenen noch vorkommt: 1 / Wurzel 2 */
	constexpr double MaxPart = UE_DOUBLE_INV_SQRT_2;
	constexpr int32 PartMask = 0x7FFF;

	FQuat UnpackRotation(const uint16 (&Packed)[3])
	{
		const int32 Largest = (Packed[0] >> 15) | ((Packed[1] >> 15) << 1);
		double Parts[4];
		double SquareSum = 0.0;
		for (int32 Index = 0; Index < 3; ++Index)
		{
			const double Value = ((Packed[Index] & PartMask) * 2.0 / PartMask - 1.0) * MaxPart;
			Parts[(Largest + 1 + Index) % 4] = Value;
			SquareSum += Value * Value;
		}
		Parts[Largest] = FMath::Sqrt(FMath::Max(0.0, 1.0 - SquareSum));
		return FQuat(Parts[0], Parts[1], Parts[2], Parts[3]);
	}

	/** Mischt ohne Winkelfunktionen. Zwei Bilder nacheinander liegen so nah beieinander, dass es keinen Unterschied macht. */
	FQuat Blend(const FQuat& From, const FQuat& To, double To01)
	{
		const double Sign = From.X * To.X + From.Y * To.Y + From.Z * To.Z + From.W * To.W < 0.0 ? -1.0 : 1.0;
		const double A = 1.0 - To01;
		const double B = To01 * Sign;
		FQuat Result(From.X * A + To.X * B, From.Y * A + To.Y * B, From.Z * A + To.Z * B, From.W * A + To.W * B);
		Result.Normalize();
		return Result;
	}
}

bool USLMotionClips::SetFrames(TArray<FSLMotionFrame>&& NewFrames)
{
	int32 Next = 0;
	for (const FSLMotionClip& Clip : Clips)
	{
		if (Clip.FirstFrame != Next || Clip.FrameNum < 2)
		{
			UE_LOG(LogSLCharacter, Error, TEXT("Aufnahme %s beginnt bei Bild %d, erwartet %d"), *Clip.Name.ToString(), Clip.FirstFrame, Next);
			return false;
		}
		Next += Clip.FrameNum;
	}
	if (Next != NewFrames.Num())
	{
		UE_LOG(LogSLCharacter, Error, TEXT("Die Aufnahmen brauchen %d Bilder, die Datei hat %d"), Next, NewFrames.Num());
		return false;
	}
	Frames = MoveTemp(NewFrames);
	return true;
}

int32 USLMotionClips::FindClip(int32 FrameIndex) const
{
	return Algo::UpperBoundBy(Clips, FrameIndex, [](const FSLMotionClip& Clip) { return Clip.FirstFrame; }) - 1;
}

USLMotionClips::FRoot USLMotionClips::GetRoot(const FSLMotionPlace& Place) const
{
	const FSLMotionClip& Clip = Clips[Place.Clip];
	// Außerhalb zählt das erste oder letzte Paar von Bildern weiter.
	const int32 First = FMath::Clamp(FMath::FloorToInt32(Place.Frame), 0, Clip.FrameNum - 2);
	const double To01 = Place.Frame - First;
	const FSLMotionFrame& From = GetFrame(Clip, First);
	const FSLMotionFrame& To = GetFrame(Clip, First + 1);
	const double Side = Place.bMirrored ? -1.0 : 1.0;
	FRoot Root;
	Root.LocationCm = FVector2D(FMath::Lerp<double>(From.Root[0], To.Root[0], To01), FMath::Lerp<double>(From.Root[1], To.Root[1], To01) * Side);
	Root.YawRad = FMath::Lerp<double>(From.Root[2], To.Root[2], FMath::Clamp(To01, 0.0, 1.0)) * Side;
	return Root;
}

FVector2D USLMotionClips::GetVelocityCmPerSec(const FSLMotionPlace& Place) const
{
	FSLMotionPlace Earlier = Place;
	FSLMotionPlace Later = Place;
	Earlier.Frame -= 0.5;
	Later.Frame += 0.5;
	const FVector2D Step = (GetRoot(Later).LocationCm - GetRoot(Earlier).LocationCm) * Fps;
	const double Yaw = GetRoot(Place).YawRad;
	const double Cos = FMath::Cos(Yaw);
	const double Sin = FMath::Sin(Yaw);
	return FVector2D(Step.X * Cos + Step.Y * Sin, Step.Y * Cos - Step.X * Sin);
}

void USLMotionClips::Unpack(const FSLMotionFrame& Frame, FSLMotionPose& OutPose)
{
	constexpr double PelvisUnitCm = 0.01;
	for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		OutPose.Local[Joint] = UnpackRotation(Frame.Rotations[Joint]);
	}
	OutPose.PelvisCm = FVector(Frame.Pelvis[0], Frame.Pelvis[1], Frame.Pelvis[2]) * PelvisUnitCm;
}

void USLMotionClips::GetPose(const FSLMotionPlace& Place, FSLMotionPose& OutPose) const
{
	const FSLMotionClip& Clip = Clips[Place.Clip];
	const int32 First = FMath::Clamp(FMath::FloorToInt32(Place.Frame), 0, Clip.FrameNum - 2);
	const double To01 = FMath::Clamp(Place.Frame - First, 0.0, 1.0);
	FSLMotionPose From;
	FSLMotionPose To;
	Unpack(GetFrame(Clip, First), From);
	Unpack(GetFrame(Clip, First + 1), To);
	for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		const FQuat Rotation = Blend(From.Local[Joint], To.Local[Joint], To01);
		if (Place.bMirrored)
		{
			// Gespiegelt an der Ebene zwischen links und rechts
			OutPose.Local[FSLMotionSkeleton::GetMirrored(Joint)] = FQuat(-Rotation.X, Rotation.Y, -Rotation.Z, Rotation.W);
		}
		else
		{
			OutPose.Local[Joint] = Rotation;
		}
	}
	OutPose.PelvisCm = FMath::Lerp(From.PelvisCm, To.PelvisCm, To01);
	OutPose.PelvisCm.Y *= Place.bMirrored ? -1.0 : 1.0;
}

uint8 USLMotionClips::GetContacts(const FSLMotionPlace& Place) const
{
	const uint8 Contacts = GetFrame(Clips[Place.Clip], FMath::RoundToInt32(Place.Frame)).Contacts;
	return Place.bMirrored ? static_cast<uint8>(((Contacts & 1) << 1) | (Contacts >> 1)) : Contacts;
}

void USLMotionClips::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	int32 Count = Frames.Num();
	Ar << Count;
	if (Ar.IsLoading())
	{
		// Eine beschädigte Datei darf keinen riesigen Speicher anfordern.
		constexpr int32 MaxCount = 2000000;
		if (Count < 0 || Count > MaxCount)
		{
			Ar.SetError();
			return;
		}
		Frames.SetNumUninitialized(Count);
	}
	Ar.Serialize(Frames.GetData(), static_cast<int64>(Count) * sizeof(FSLMotionFrame));
}
