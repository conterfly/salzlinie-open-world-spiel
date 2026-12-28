#include "SLPlantNoise.h"

namespace
{
	double GetCorner(int64 X, int64 Y, uint32 Salt)
	{
		return FSLPlantDice(static_cast<int32>(X), static_cast<int32>(Y), Salt).Next();
	}

	/** Zwischen den Ecken eines Rasters weich gemischt. */
	double GetOctave(const FVector2D& Place, uint32 Salt)
	{
		const double CellX = FMath::FloorToDouble(Place.X);
		const double CellY = FMath::FloorToDouble(Place.Y);
		const double ShareX = FMath::SmoothStep(0.0, 1.0, Place.X - CellX);
		const double ShareY = FMath::SmoothStep(0.0, 1.0, Place.Y - CellY);
		const int64 X = static_cast<int64>(CellX);
		const int64 Y = static_cast<int64>(CellY);
		const double Low = FMath::Lerp(GetCorner(X, Y, Salt), GetCorner(X + 1, Y, Salt), ShareX);
		const double High = FMath::Lerp(GetCorner(X, Y + 1, Salt), GetCorner(X + 1, Y + 1, Salt), ShareX);
		return FMath::Lerp(Low, High, ShareY);
	}
}

FSLPlantDice::FSLPlantDice(int32 CellX, int32 CellY, uint32 Salt)
	: State((static_cast<uint64>(static_cast<uint32>(CellX)) << 32 | static_cast<uint32>(CellY)) ^ (static_cast<uint64>(Salt) * 0x9E3779B97F4A7C15ull))
{
	// Die erste Zahl benachbarter Zellen hinge sonst sichtbar zusammen.
	Next();
}

double FSLPlantDice::Next()
{
	// SplitMix64: kurz, schnell und ohne sichtbare Muster
	State += 0x9E3779B97F4A7C15ull;
	uint64 Mixed = State;
	Mixed = (Mixed ^ (Mixed >> 30)) * 0xBF58476D1CE4E5B9ull;
	Mixed = (Mixed ^ (Mixed >> 27)) * 0x94D049BB133111EBull;
	Mixed ^= Mixed >> 31;
	constexpr double Scale = 1.0 / static_cast<double>(1ull << 53);
	return static_cast<double>(Mixed >> 11) * Scale;
}

double FSLPlantNoise::Get(const FVector2D& PlaceCm, double PatchCm, uint32 Salt)
{
	// Die zweite Lage macht die Ränder der Flecken unregelmäßig.
	constexpr double FineShare = 0.3;
	constexpr double FineCount = 4.0;
	const FVector2D Place = PlaceCm / PatchCm;
	return GetOctave(Place, Salt) * (1.0 - FineShare) + GetOctave(Place * FineCount, Salt + 1) * FineShare;
}

double FSLPlantNoise::FindLevel(double Share01, uint32 Salt)
{
	// Stichprobe auf einem großen Stück Muster, weit genug auseinander, damit die Werte unabhängig sind
	constexpr int32 SideCount = 48;
	constexpr double Step = 1.37;
	TArray<double> Values;
	Values.Reserve(SideCount * SideCount);
	for (int32 Y = 0; Y < SideCount; ++Y)
	{
		for (int32 X = 0; X < SideCount; ++X)
		{
			Values.Add(Get(FVector2D(X, Y) * Step, 1.0, Salt));
		}
	}
	Values.Sort();
	const int32 Index = FMath::Clamp(FMath::RoundToInt32((1.0 - Share01) * Values.Num()), 0, Values.Num() - 1);
	return Values[Index];
}
