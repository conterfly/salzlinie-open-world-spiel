#include "Debug/SLInputRecording.h"

#include "Algo/BinarySearch.h"
#include "Save/SLSaveFile.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace
{
	constexpr uint32 RecordingMagic = 0x4E494C53;
	constexpr int32 RecordingVersion = 1;

	void Serialize(FArchive& Ar, FSLInputEvent& Event)
	{
		// Als Text, denn die Nummern von FName gelten nur in einem Programmlauf.
		FString Key = Event.Key.ToString();
		Ar << Event.TimeSec << Key << Event.Event << Event.Amount << Event.SampleCount;
		Event.Key = FName(*Key);
	}

	void Serialize(FArchive& Ar, FSLInputFrame& Frame)
	{
		Ar << Frame.TimeSec << Frame.View << Frame.Location << Frame.Velocity << Frame.bFalling;
	}

	void Serialize(FArchive& Ar, FSLInputSeed& Seed)
	{
		Ar << Seed.TimeSec << Seed.Seed;
	}

	template <typename ItemType>
	void SerializeAll(FArchive& Ar, TArray<ItemType>& Items)
	{
		int32 Count = Items.Num();
		Ar << Count;
		if (Ar.IsLoading())
		{
			// Beschädigte Zahlen dürfen keinen riesigen Speicher anfordern: Jeder Eintrag braucht mindestens 8 Byte.
			if (Count < 0 || Count > (Ar.TotalSize() - Ar.Tell()) / 8)
			{
				Ar.SetError();
				return;
			}
			Items.SetNum(Count);
		}
		for (ItemType& Item : Items)
		{
			if (!Ar.IsError())
			{
				Serialize(Ar, Item);
			}
		}
	}

	void SerializeBody(FArchive& Ar, FSLInputRecording& Recording, TArray<uint8>& Start)
	{
		Ar << Recording.DurationSec << Start;
		SerializeAll(Ar, Recording.Held);
		SerializeAll(Ar, Recording.Events);
		SerializeAll(Ar, Recording.Frames);
		SerializeAll(Ar, Recording.Seeds);
	}
}

void FSLInputRecording::Append(const FSLInputRecording& Next)
{
	const double OffsetSec = DurationSec;
	const auto Add = [OffsetSec](auto& Target, const auto& Source)
	{
		for (auto Item : Source)
		{
			Item.TimeSec += OffsetSec;
			Target.Add(Item);
		}
	};
	Add(Events, Next.Events);
	Add(Frames, Next.Frames);
	Add(Seeds, Next.Seeds);
	DurationSec += Next.DurationSec;
}

FSLInputFrame FSLInputRecording::GetFrameAt(double TimeSec) const
{
	if (Frames.IsEmpty())
	{
		return FSLInputFrame();
	}
	const int32 After = Algo::UpperBoundBy(Frames, TimeSec, &FSLInputFrame::TimeSec);
	if (After == 0 || After == Frames.Num())
	{
		return After == 0 ? Frames[0] : Frames.Last();
	}
	const FSLInputFrame& Left = Frames[After - 1];
	const FSLInputFrame& Right = Frames[After];
	const double Alpha = (TimeSec - Left.TimeSec) / FMath::Max(UE_DOUBLE_SMALL_NUMBER, Right.TimeSec - Left.TimeSec);
	FSLInputFrame Mixed;
	Mixed.TimeSec = TimeSec;
	Mixed.View = Left.View + (Right.View - Left.View).GetNormalized() * Alpha;
	Mixed.Location = FMath::Lerp(Left.Location, Right.Location, Alpha);
	return Mixed;
}

TArray<uint8> FSLInputRecording::Encode() const
{
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	uint32 Magic = RecordingMagic;
	int32 Version = RecordingVersion;
	Writer << Magic << Version;
	FSLInputRecording Copy = *this;
	TArray<uint8> StartBytes = FSLSaveFile::Encode(Start);
	SerializeBody(Writer, Copy, StartBytes);
	return Bytes;
}

bool FSLInputRecording::Decode(const TArray<uint8>& Bytes, FSLInputRecording& OutRecording)
{
	FMemoryReader Reader(Bytes);
	uint32 Magic = 0;
	int32 Version = 0;
	Reader << Magic << Version;
	if (Reader.IsError() || Magic != RecordingMagic || Version != RecordingVersion)
	{
		return false;
	}
	OutRecording = FSLInputRecording();
	TArray<uint8> StartBytes;
	SerializeBody(Reader, OutRecording, StartBytes);
	return !Reader.IsError() && OutRecording.IsValid() && FSLSaveFile::Decode(StartBytes, OutRecording.Start) == ESLSaveResult::Ok;
}
