#include "SLFxBurst.h"

namespace
{
	/** Freier Flug mit Luftwiderstand, genau gelöst: Das Tempo nähert sich dem Endtempo an. */
	struct FFxPath
	{
		FVector3f From;
		FVector3f Speed;
		FVector3f EndSpeed;
		float Drag;

		FVector3f GetPlace(float Seconds) const { return From + EndSpeed * Seconds + (Speed - EndSpeed) * ((1.0f - FMath::Exp(-Drag * Seconds)) / Drag); }
		FVector3f GetSpeed(float Seconds) const { return EndSpeed + (Speed - EndSpeed) * FMath::Exp(-Drag * Seconds); }
	};

	/** Danach bleibt ein Stein liegen. SLFxCode::Fly rechnet mit denselben Zahlen. */
	constexpr int32 MaxBounceCount = 3;
	constexpr int32 SplitCount = 12;
	constexpr float SlideShare = 0.7f;

	FVector3f GetCone(const FVector3f& Axis, float CosSpread, float First, float Second)
	{
		const float Cos = FMath::Lerp(1.0f, CosSpread, First);
		const float Sin = FMath::Sqrt(FMath::Max(1.0f - Cos * Cos, 0.0f));
		const float Turn = UE_TWO_PI * Second;
		const FVector3f Helper = FMath::Abs(Axis.Z) < 0.9f ? FVector3f(0.0f, 0.0f, 1.0f) : FVector3f(1.0f, 0.0f, 0.0f);
		const FVector3f Side = FVector3f::CrossProduct(Helper, Axis).GetSafeNormal();
		return Axis * Cos + (Side * FMath::Cos(Turn) + FVector3f::CrossProduct(Axis, Side) * FMath::Sin(Turn)) * Sin;
	}
}

double FSLFxFlight::GetPassedSec(const FSLFxBurst& Burst, double ClockSec)
{
	const double Passed = ClockSec - Burst.StartSec;
	return Passed < -0.5 * ClockWrapSec ? Passed + ClockWrapSec : Passed;
}

float FSLFxFlight::GetRandom01(uint32 Index, uint32 Cycle, uint32 Seed, uint32 Channel)
{
	uint32 Value = Index * 374761393u + Cycle * 668265263u + Seed * 1440662683u + Channel * 2654435761u;
	Value = (Value ^ (Value >> 13)) * 1274126177u;
	Value = (Value ^ (Value >> 15)) * 2246822519u;
	return static_cast<float>((Value ^ (Value >> 16)) & 0xFFFFu) / 65535.0f;
}

FSLFxParticle FSLFxFlight::Get(const FSLFxBurst& Burst, int32 Index, double PassedSec)
{
	FSLFxParticle Result;
	const uint32 Number = static_cast<uint32>(Index);
	const uint32 Seed = static_cast<uint32>(Burst.Seed);
	if (Index >= FMath::RoundToInt32(Burst.Count))
	{
		return Result;
	}
	const bool bLoops = Burst.StopSec >= 0.0f;
	const float Span = bLoops ? Burst.LifeSec : Burst.BirthSec;
	const float Delay = (Index + GetRandom01(Number, 0u, Seed, 0u)) / FMath::Max(Burst.Count, 1.0f) * Span;
	const float Running = static_cast<float>(PassedSec) - Delay;
	const float CycleNumber = bLoops ? FMath::FloorToFloat(Running / Burst.LifeSec) : 0.0f;
	const float Seconds = Running - CycleNumber * Burst.LifeSec;
	const uint32 Cycle = static_cast<uint32>(FMath::Max(CycleNumber, 0.0f)) % static_cast<uint32>(CycleCount);
	const float Life = Burst.LifeSec * (0.6f + 0.4f * GetRandom01(Number, Cycle, Seed, 1u));
	if (Running < 0.0f || Seconds >= Life || (bLoops && Delay + CycleNumber * Burst.LifeSec > Burst.StopSec)
		|| GetRandom01(Number, Cycle, Seed, 18u) < FMath::Frac(Burst.Seed))
	{
		return Result;
	}
	Result.bAlive = true;
	Result.Age01 = Seconds / Life;

	const float SpeedShare = GetRandom01(Number, Cycle, Seed, 4u);
	const FVector3f Away = GetCone(FVector3f(0.0f, 0.0f, 1.0f), -1.0f, GetRandom01(Number, Cycle, Seed, 5u), GetRandom01(Number, Cycle, Seed, 6u));
	FFxPath Path;
	Path.Drag = Burst.Drag;
	Path.EndSpeed = Burst.Air + FVector3f(0.0f, 0.0f, Burst.Lift / Burst.Drag);
	const FVector3f Shot = GetCone(Burst.Axis, Burst.CosSpread, GetRandom01(Number, Cycle, Seed, 2u), GetRandom01(Number, Cycle, Seed, 3u));
	Path.Speed = Burst.Move + Shot * FMath::Lerp(Burst.MinSpeed, Burst.MaxSpeed, SpeedShare);
	const FVector3f Ground(Burst.GroundX, Burst.GroundY, FMath::Sqrt(FMath::Max(1.0f - Burst.GroundX * Burst.GroundX - Burst.GroundY * Burst.GroundY, 0.01f)));
	const float Base = Burst.GroundHeight * Ground.Z;
	const auto GetHeight = [&Ground, Base](const FVector3f& Place) { return Base + FVector3f::DotProduct(Place, Ground); };
	Path.From = Away * (Burst.Source * FMath::Pow(GetRandom01(Number, Cycle, Seed, 7u), 1.0f / 3.0f));
	Path.From += Ground * FMath::Max(-GetHeight(Path.From), 0.0f);

	float Left = Seconds;
	bool bLies = false;
	for (int32 Bounce = 0; Bounce < MaxBounceCount && Burst.Bounce > 0.0f && !bLies && GetHeight(Path.GetPlace(Left)) < 0.0f; ++Bounce)
	{
		float Low = 0.0f;
		float High = Left;
		for (int32 Split = 0; Split < SplitCount; ++Split)
		{
			const float Middle = 0.5f * (Low + High);
			(GetHeight(Path.GetPlace(Middle)) < 0.0f ? High : Low) = Middle;
		}
		const FVector3f Hit = Path.GetPlace(Low);
		const FVector3f Impact = Path.GetSpeed(Low);
		const float Into = FVector3f::DotProduct(Impact, Ground);
		Path.From = Hit + Ground * FMath::Max(-GetHeight(Hit), 0.0f);
		Path.Speed = (Impact - Ground * Into) * SlideShare + Ground * (FMath::Abs(Into) * Burst.Bounce);
		Left -= Low;
		constexpr float RestSpeed = 25.0f;
		bLies = FMath::Abs(Into) * Burst.Bounce < RestSpeed;
	}
	Result.Place = bLies ? Path.From : Path.GetPlace(Left);
	Result.Speed = bLies ? FVector3f::ZeroVector : Path.GetSpeed(Left);
	if (!bLies && Burst.Swirl > 0.0f)
	{
		const FVector3f Wave(GetRandom01(Number, Cycle, Seed, 8u), GetRandom01(Number, Cycle, Seed, 9u), GetRandom01(Number, Cycle, Seed, 10u));
		const auto Swing = [Seconds](float Phase) { return FMath::Sin(UE_TWO_PI * Phase + Seconds * (1.5f + 2.0f * Phase)) - FMath::Sin(UE_TWO_PI * Phase); };
		Result.Place += FVector3f(Swing(Wave.X), Swing(Wave.Y), 0.5f * Swing(Wave.Z)) * (Burst.Swirl * 0.5f * Result.Age01);
	}
	Result.Place += Ground * FMath::Max(-GetHeight(Result.Place), 0.0f);
	const float Growth = 1.0f - FMath::Square(1.0f - Result.Age01);
	Result.Size = FMath::Lerp(Burst.StartSize, Burst.EndSize, Growth) * (0.7f + 0.6f * GetRandom01(Number, Cycle, Seed, 11u));
	return Result;
}

FBox FSLFxFlight::GetBounds(const FSLFxBurst& Burst)
{
	// Grenzen der Bahn je Achse: Endtempo mal Zeit, dazu der Weg des Schwungs, bis ihn die Luft gebremst hat.
	const float Life = Burst.LifeSec;
	const float Reach = (1.0f - FMath::Exp(-Burst.Drag * Life)) / Burst.Drag;
	const FVector3f EndSpeed = Burst.Air + FVector3f(0.0f, 0.0f, Burst.Lift / Burst.Drag);
	const float SinSpread = Burst.CosSpread > 0.0f ? FMath::Sqrt(FMath::Max(1.0f - Burst.CosSpread * Burst.CosSpread, 0.0f)) : 1.0f;
	FBox Box(ForceInit);
	const auto GetRange = [&](float AxisShare, float Move, float End, float& OutLow, float& OutHigh)
	{
		// Kegel um die Achse: höchster und tiefster Anteil in dieser Richtung
		const float Across = SinSpread * FMath::Sqrt(FMath::Max(1.0f - AxisShare * AxisShare, 0.0f));
		const float Along = AxisShare * Burst.CosSpread;
		const float Most = AxisShare >= Burst.CosSpread ? 1.0f : Along + Across;
		const float Least = -AxisShare >= Burst.CosSpread ? -1.0f : Along - Across;
		const float Fast = Burst.MaxSpeed;
		const float Low = (Move + FMath::Min3(Least, Along, AxisShare) * Fast) * Reach + FMath::Min(End, 0.0f) * Life - FMath::Max(End, 0.0f) * Reach;
		const float High = (Move + FMath::Max3(Most, Along, AxisShare) * Fast) * Reach + FMath::Max(End, 0.0f) * Life - FMath::Min(End, 0.0f) * Reach;
		OutLow = FMath::Min(Low, 0.0f);
		OutHigh = FMath::Max(High, 0.0f);
	};
	FVector3f Low;
	FVector3f High;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		GetRange(Burst.Axis[Axis], Burst.Move[Axis], EndSpeed[Axis], Low[Axis], High[Axis]);
	}
	// Tiefer als der Boden fällt nichts. An einem Hang liegt er seitlich tiefer.
	const float GroundZ = FMath::Sqrt(FMath::Max(1.0f - Burst.GroundX * Burst.GroundX - Burst.GroundY * Burst.GroundY, 0.01f));
	const float SideReach = FMath::Max(FMath::Max(-Low.X, High.X), FMath::Max(-Low.Y, High.Y)) + Burst.Source;
	const float Fall = FMath::Sqrt(Burst.GroundX * Burst.GroundX + Burst.GroundY * Burst.GroundY) / GroundZ * SideReach * UE_SQRT_2;
	Low.Z = FMath::Max(Low.Z, -Burst.GroundHeight - Fall);
	High.Z = FMath::Max(High.Z, Fall - Burst.GroundHeight);
	Box += FVector(Low);
	Box += FVector(High);
	constexpr double SizeShare = 1.3 * UE_DOUBLE_SQRT_2 / 2.0;
	const double StreakCm = Burst.StreakSec * (FMath::Max(Burst.MaxSpeed, 0.0f) + Burst.Move.Size() + EndSpeed.Size());
	return Box.ExpandBy(Burst.Source + Burst.Swirl + SizeShare * FMath::Max(Burst.StartSize, Burst.EndSize) + StreakCm);
}
