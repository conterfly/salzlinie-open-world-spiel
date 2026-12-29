#include "SLMotionDatabase.h"

#include "Math/VectorRegister.h"
#include "Serialization/Archive.h"

namespace
{
	constexpr int32 SmallCount = 16;
	constexpr int32 LargeCount = 64;

	/** So viele Bilder vor dem Ende einer Aufnahme lohnt sich der Einstieg nicht mehr. */
	constexpr int32 MinRestFrames = 8;

	/** Näher an der laufenden Stelle ist ein Treffer kein Wechsel. */
	constexpr double SamePlaceFrames = 8.0;

	float Sum(const VectorRegister4Float& Vector)
	{
		alignas(16) float Parts[4];
		VectorStoreAligned(Vector, Parts);
		return Parts[0] + Parts[1] + Parts[2] + Parts[3];
	}

	/** Quadrat des Abstands. Bricht ab, sobald Limit überschritten ist. */
	float GetDistance(const float* Left, const float* Right, float Limit)
	{
		VectorRegister4Float Total = VectorZeroFloat();
		for (int32 Index = 0; Index < FSLMotionFeatures::Count; Index += 4)
		{
			const VectorRegister4Float Difference = VectorSubtract(VectorLoad(Left + Index), VectorLoad(Right + Index));
			Total = VectorMultiplyAdd(Difference, Difference, Total);
			// Die ersten zwölf Zahlen sind der Weg. Er sortiert das meiste aus.
			if (Index == 8 && Sum(Total) >= Limit)
			{
				return Limit;
			}
		}
		return Sum(Total);
	}

	/** Quadrat des kleinsten Abstands zu irgendeinem Punkt in der Hülle. */
	float GetBoundsDistance(const float* Query, const float* Min, const float* Max)
	{
		const VectorRegister4Float Zero = VectorZeroFloat();
		VectorRegister4Float Total = Zero;
		for (int32 Index = 0; Index < FSLMotionFeatures::Count; Index += 4)
		{
			const VectorRegister4Float Value = VectorLoad(Query + Index);
			const VectorRegister4Float Below = VectorSubtract(VectorLoad(Min + Index), Value);
			const VectorRegister4Float Above = VectorSubtract(Value, VectorLoad(Max + Index));
			const VectorRegister4Float Outside = VectorMax(VectorMax(Below, Above), Zero);
			Total = VectorMultiplyAdd(Outside, Outside, Total);
		}
		return Sum(Total);
	}
}

float USLMotionDatabase::GetCost(const FSLMotionFeatures& Left, const FSLMotionFeatures& Right)
{
	return GetDistance(Left.Values, Right.Values, UE_BIG_NUMBER);
}

void USLMotionDatabase::Build(const USLMotionClips& InClips, const USLMotionSchema& Schema, ESLMotionLabel InLabel, const TArray<FName>& MirroredStyles)
{
	Clips = &InClips;
	Label = InLabel;
	Styles.Reset();
	Entries.Reset();
	Features.Reset();

	TArray<FName> Names;
	for (const FSLMotionClip& Clip : InClips.Clips)
	{
		Names.AddUnique(Clip.Style);
	}
	const uint8 Bit = static_cast<uint8>(1 << static_cast<int32>(InLabel));
	for (const FName& Style : Names)
	{
		FSLMotionStyleRange Range;
		Range.Style = Style;
		Range.FirstIndex = Entries.Num();
		const int32 SideCount = MirroredStyles.Contains(Style) ? 2 : 1;
		for (int32 Side = 0; Side < SideCount; ++Side)
		{
			for (int32 ClipIndex = 0; ClipIndex < InClips.Clips.Num(); ++ClipIndex)
			{
				const FSLMotionClip& Clip = InClips.Clips[ClipIndex];
				for (int32 Frame = 0; Clip.Style == Style && Frame < Clip.FrameNum - MinRestFrames; ++Frame)
				{
					if ((InClips.GetFrame(Clip, Frame).Labels & Bit) != 0)
					{
						Entries.Add(static_cast<uint32>(Clip.FirstFrame + Frame) * 2 + Side);
						FSLMotionFeatures& Item = Features.Add_GetRef(USLMotionSchema::Extract(InClips, { ClipIndex, static_cast<double>(Frame), Side == 1 }));
						Schema.Normalize(Item);
					}
				}
			}
		}
		Range.EntryNum = Entries.Num() - Range.FirstIndex;
		if (Range.EntryNum == 0)
		{
			continue;
		}
		Styles.Add(Range);
		// Jede Gangart beginnt mit einer neuen Gruppe. Die Lücke füllt der letzte Eintrag.
		while (Entries.Num() % LargeCount != 0)
		{
			const uint32 LastEntry = Entries.Last();
			const FSLMotionFeatures LastFeatures = Features.Last();
			Entries.Add(LastEntry);
			Features.Add(LastFeatures);
		}
	}
	BuildBounds();
}

void USLMotionDatabase::BuildBounds()
{
	const auto Fill = [this](TArray<FBounds>& OutBounds, int32 GroupCount)
	{
		OutBounds.SetNumUninitialized(FMath::DivideAndRoundUp(Features.Num(), GroupCount));
		for (int32 Group = 0; Group < OutBounds.Num(); ++Group)
		{
			FBounds& Bounds = OutBounds[Group];
			const int32 First = Group * GroupCount;
			const int32 End = FMath::Min(First + GroupCount, Features.Num());
			for (int32 Index = 0; Index < FSLMotionFeatures::Count; ++Index)
			{
				Bounds.Min[Index] = Bounds.Max[Index] = Features[First].Values[Index];
				for (int32 Item = First + 1; Item < End; ++Item)
				{
					Bounds.Min[Index] = FMath::Min(Bounds.Min[Index], Features[Item].Values[Index]);
					Bounds.Max[Index] = FMath::Max(Bounds.Max[Index], Features[Item].Values[Index]);
				}
			}
		}
	};
	Fill(SmallBounds, SmallCount);
	Fill(LargeBounds, LargeCount);
}

const FSLMotionStyleRange* USLMotionDatabase::FindRange(FName Style) const
{
	return Styles.FindByPredicate([Style](const FSLMotionStyleRange& Range) { return Range.Style == Style; });
}

bool USLMotionDatabase::IsNear(uint32 Entry, const FSLMotionPlace& Current) const
{
	return Current.IsValid() && ((Entry & 1) != 0) == Current.bMirrored
		&& FMath::Abs(static_cast<double>(Entry / 2) - Clips->Clips[Current.Clip].FirstFrame - Current.Frame) < SamePlaceFrames;
}

void USLMotionDatabase::Search(FName Style, const FSLMotionFeatures& Query, const FSLMotionPlace& Current, FSLMotionHit& InOutBest) const
{
	const FSLMotionStyleRange* const Range = FindRange(Style);
	if (Range == nullptr || Clips == nullptr)
	{
		return;
	}
	int32 BestIndex = INDEX_NONE;
	const int32 End = Range->FirstIndex + Range->EntryNum;
	for (int32 Large = Range->FirstIndex; Large < End; Large += LargeCount)
	{
		const FBounds& Hull = LargeBounds[Large / LargeCount];
		if (GetBoundsDistance(Query.Values, Hull.Min, Hull.Max) >= InOutBest.Cost)
		{
			continue;
		}
		const int32 LargeEnd = FMath::Min(Large + LargeCount, End);
		for (int32 Small = Large; Small < LargeEnd; Small += SmallCount)
		{
			const FBounds& Part = SmallBounds[Small / SmallCount];
			if (GetBoundsDistance(Query.Values, Part.Min, Part.Max) >= InOutBest.Cost)
			{
				continue;
			}
			const int32 SmallEnd = FMath::Min(Small + SmallCount, End);
			for (int32 Index = Small; Index < SmallEnd; ++Index)
			{
				const float Cost = GetDistance(Query.Values, Features[Index].Values, InOutBest.Cost);
				if (Cost < InOutBest.Cost && !IsNear(Entries[Index], Current))
				{
					InOutBest.Cost = Cost;
					BestIndex = Index;
				}
			}
		}
	}
	if (BestIndex != INDEX_NONE)
	{
		const int32 Frame = static_cast<int32>(Entries[BestIndex] / 2);
		const int32 Clip = Clips->FindClip(Frame);
		InOutBest.Place = { Clip, static_cast<double>(Frame - Clips->Clips[Clip].FirstFrame), (Entries[BestIndex] & 1) != 0 };
	}
}

int64 USLMotionDatabase::GetSizeBytes() const
{
	return static_cast<int64>(Entries.GetAllocatedSize()) + Features.GetAllocatedSize() + SmallBounds.GetAllocatedSize() + LargeBounds.GetAllocatedSize();
}

void USLMotionDatabase::Serialize(FArchive& Ar)
{
	Super::Serialize(Ar);
	int32 Count = Entries.Num();
	Ar << Count;
	if (Ar.IsLoading())
	{
		// Eine beschädigte Datei darf keinen riesigen Speicher anfordern.
		constexpr int32 MaxCount = 4000000;
		if (Count < 0 || Count > MaxCount)
		{
			Ar.SetError();
			return;
		}
		Entries.SetNumUninitialized(Count);
		Features.SetNumUninitialized(Count);
	}
	Ar.Serialize(Entries.GetData(), static_cast<int64>(Count) * sizeof(uint32));
	Ar.Serialize(Features.GetData(), static_cast<int64>(Count) * sizeof(FSLMotionFeatures));
}

void USLMotionDatabase::PostLoad()
{
	Super::PostLoad();
	BuildBounds();
}
