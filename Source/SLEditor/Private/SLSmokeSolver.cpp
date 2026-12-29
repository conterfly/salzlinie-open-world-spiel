#include "SLSmokeSolver.h"

#include "Async/ParallelFor.h"

namespace
{
	/** Weiches Zufallsfeld zum Anrühren der Quelle, etwa -1 bis 1. */
	struct FStirNoise
	{
		static float Corner(int32 X, int32 Y, int32 Z, int32 Salt)
		{
			uint32 Value = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + static_cast<uint32>(Z) * 1440662683u + static_cast<uint32>(Salt) * 2654435761u;
			Value = (Value ^ (Value >> 13)) * 1274126177u;
			Value = (Value ^ (Value >> 15)) * 2246822519u;
			return static_cast<float>((Value >> 8) & 0xFFFFu) / 32767.5f - 1.0f;
		}

		static float Get(const FVector3f& Place, int32 Salt)
		{
			const int32 X = FMath::FloorToInt32(Place.X);
			const int32 Y = FMath::FloorToInt32(Place.Y);
			const int32 Z = FMath::FloorToInt32(Place.Z);
			const auto Fade = [](float Alpha) { return Alpha * Alpha * (3.0f - 2.0f * Alpha); };
			const float Fx = Fade(Place.X - X);
			const float Fy = Fade(Place.Y - Y);
			const float Fz = Fade(Place.Z - Z);
			const auto Line = [&](int32 Dy, int32 Dz) { return FMath::Lerp(Corner(X, Y + Dy, Z + Dz, Salt), Corner(X + 1, Y + Dy, Z + Dz, Salt), Fx); };
			return FMath::Lerp(FMath::Lerp(Line(0, 0), Line(1, 0), Fy), FMath::Lerp(Line(0, 1), Line(1, 1), Fy), Fz);
		}
	};

	/** Mischt die acht Zellen um eine Stelle in Zelleneinheiten. */
	float SampleCells(const float* Field, int32 Size, float X, float Y, float Z)
	{
		const float Last = static_cast<float>(Size) - 1.001f;
		const float Px = FMath::Clamp(X, 0.0f, Last);
		const float Py = FMath::Clamp(Y, 0.0f, Last);
		const float Pz = FMath::Clamp(Z, 0.0f, Last);
		const int32 Cx = static_cast<int32>(Px);
		const int32 Cy = static_cast<int32>(Py);
		const int32 Cz = static_cast<int32>(Pz);
		const float Fx = Px - Cx;
		const float Fy = Py - Cy;
		const float Fz = Pz - Cz;
		const int32 Layer = Size * Size;
		const float* const Cell = Field + Cx + Size * Cy + Layer * Cz;
		const auto Line = [Cell, Fx](int32 Offset) { return Cell[Offset] + (Cell[Offset + 1] - Cell[Offset]) * Fx; };
		const float Low = Line(0) + (Line(Size) - Line(0)) * Fy;
		const float High = Line(Layer) + (Line(Layer + Size) - Line(Layer)) * Fy;
		return Low + (High - Low) * Fz;
	}
}

FSLSmokeSolver::FSLSmokeSolver(const FSLSmokeRecipe& InRecipe, int32 InSize, int32 InStepCount)
	: Recipe(InRecipe)
	, Size(FMath::Max(InSize, 8))
	, StepCount(FMath::Max(InStepCount, 1))
{
	const int32 CellCount = Size * Size * Size;
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		Speed[Axis].SetNumZeroed(CellCount);
		Flow[Axis].SetNumZeroed(CellCount);
		Work[Axis].SetNumZeroed(CellCount);
	}
	Smoke.SetNumZeroed(CellCount);
	Heat.SetNumZeroed(CellCount);
	Pressure.SetNumZeroed(CellCount);
}

void FSLSmokeSolver::ForRows(TFunctionRef<void(int32 Y, int32 Z)> Row) const
{
	ParallelFor(Size - 2, [this, &Row](int32 Slice)
	{
		for (int32 Y = 1; Y < Size - 1; ++Y)
		{
			Row(Y, Slice + 1);
		}
	});
}

void FSLSmokeSolver::Step()
{
	Feed();
	Push();
	AddCurl();
	MakeSolenoidal();
	Follow();
	// Die Drehung liegt noch in den Hilfsfeldern, Carry braucht dort einen leeren Rand.
	FMemory::Memzero(Work[1].GetData(), Work[1].Num() * sizeof(float));
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		Flow[Axis] = Speed[Axis];
	}
	for (int32 Axis = 0; Axis < 3; ++Axis)
	{
		Carry(Speed[Axis], Axis, 1.0f);
	}
	Carry(Smoke, INDEX_NONE, static_cast<float>(Recipe.SmokeKeep));
	Carry(Heat, INDEX_NONE, static_cast<float>(Recipe.HeatKeep));
	Travelled += Travel;
	++StepIndex;
}

void FSLSmokeSolver::Feed()
{
	const double Time01 = static_cast<double>(StepIndex) / StepCount;
	if (Time01 >= Recipe.SourceTime)
	{
		return;
	}
	const float Power = static_cast<float>(1.0 - Time01 / Recipe.SourceTime);
	const float Radius = static_cast<float>(Recipe.SourceRadius * Size);
	const FVector3f Center = FVector3f(0.5f * Size, 0.5f * Size, static_cast<float>(Recipe.SourceHeight * Size)) - Travelled;
	// Grobe Ballen und feine Fetzen. Das Muster läuft mit der Zeit weiter, sonst käme immer derselbe Ballen.
	const float CoarseScale = 1.6f / Radius;
	const float FineScale = 4.5f / Radius;
	const float Drift = 0.35f * StepIndex;
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 X = 1; X < Size - 1; ++X)
		{
			const FVector3f Place(static_cast<float>(X), static_cast<float>(Y), static_cast<float>(Z));
			const FVector3f Arm = Place - Center;
			const FVector3f Moved(Place.X, Place.Y, Place.Z - Drift);
			const float Ragged = Radius * (1.0f + 0.55f * FStirNoise::Get(Moved * CoarseScale, Recipe.Seed) + 0.25f * FStirNoise::Get(Moved * FineScale, Recipe.Seed + 1));
			const float Inside = FMath::Clamp((Ragged - Arm.Size()) * 0.5f, 0.0f, 1.0f);
			if (Inside <= 0.0f)
			{
				continue;
			}
			const int32 Cell = At(X, Y, Z);
			const float Blend = Inside * 0.35f;
			Smoke[Cell] = FMath::Max(Smoke[Cell], Inside);
			Heat[Cell] = FMath::Max(Heat[Cell], Inside * static_cast<float>(Recipe.Heat));
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				const float Rough = FStirNoise::Get(Moved * CoarseScale, Recipe.Seed + 10 + Axis) + 0.6f * FStirNoise::Get(Moved * FineScale, Recipe.Seed + 20 + Axis);
				const float Outward = Arm[Axis] / Radius * 0.4f;
				const float Wanted = Power * (static_cast<float>(Recipe.Stir) * (Rough + Outward) + (Axis == 2 ? static_cast<float>(Recipe.Jet) : 0.0f));
				Speed[Axis][Cell] = FMath::Lerp(Speed[Axis][Cell], Wanted, Blend);
			}
		}
	});
}

void FSLSmokeSolver::Push()
{
	const float Lift = static_cast<float>(Recipe.Lift) * 0.5f;
	const int32 Layer = Size * Size;
	float* const Up = Speed[2].GetData();
	const float* const Warmth = Heat.GetData();
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 Cell = At(1, Y, Z); Cell < At(Size - 1, Y, Z); ++Cell)
		{
			Up[Cell] += Lift * (Warmth[Cell] + Warmth[Cell - Layer]);
		}
	});
}

void FSLSmokeSolver::AddCurl()
{
	const int32 Layer = Size * Size;
	const float* const U = Speed[0].GetData();
	const float* const V = Speed[1].GetData();
	const float* const W = Speed[2].GetData();
	float* const Turn[] = { Work[0].GetData(), Work[1].GetData(), Work[2].GetData() };
	float* const Amount = Pressure.GetData();
	for (FField* const Field : { &Work[0], &Work[1], &Work[2], &Pressure })
	{
		FMemory::Memzero(Field->GetData(), Field->Num() * sizeof(float));
	}
	// Erst die Drehung jeder Zelle, dann ein Schub zum Kern des Wirbels hin.
	ForRows([&](int32 Y, int32 Z)
	{
		// Tempo in der Mitte einer Zelle, doppelt genommen
		const auto MidU = [U](int32 Cell) { return U[Cell] + U[Cell + 1]; };
		const auto MidV = [V, this](int32 Cell) { return V[Cell] + V[Cell + Size]; };
		const auto MidW = [W, Layer](int32 Cell) { return W[Cell] + W[Cell + Layer]; };
		if (Y >= Size - 2 || Z >= Size - 2)
		{
			return;
		}
		for (int32 Cell = At(1, Y, Z); Cell < At(Size - 2, Y, Z); ++Cell)
		{
			Turn[0][Cell] = 0.25f * (MidW(Cell + Size) - MidW(Cell - Size) - MidV(Cell + Layer) + MidV(Cell - Layer));
			Turn[1][Cell] = 0.25f * (MidU(Cell + Layer) - MidU(Cell - Layer) - MidW(Cell + 1) + MidW(Cell - 1));
			Turn[2][Cell] = 0.25f * (MidV(Cell + 1) - MidV(Cell - 1) - MidU(Cell + Size) + MidU(Cell - Size));
			Amount[Cell] = FMath::Sqrt(FMath::Square(Turn[0][Cell]) + FMath::Square(Turn[1][Cell]) + FMath::Square(Turn[2][Cell]));
		}
	});
	const float Strength = static_cast<float>(Recipe.Curl);
	const float* const Density = Smoke.GetData();
	float* const Out[] = { Speed[0].GetData(), Speed[1].GetData(), Speed[2].GetData() };
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 Cell = At(1, Y, Z); Cell < At(Size - 1, Y, Z); ++Cell)
		{
			// Nur wo Rauch ist, sonst zappelt die leere Luft.
			const float Share = Strength * FMath::Min(Density[Cell] * 4.0f, 1.0f);
			if (Share <= 0.0f)
			{
				continue;
			}
			FVector3f Slope(Amount[Cell + 1] - Amount[Cell - 1], Amount[Cell + Size] - Amount[Cell - Size], Amount[Cell + Layer] - Amount[Cell - Layer]);
			Slope /= Slope.Size() + 0.0001f;
			Out[0][Cell] += Share * (Slope.Y * Turn[2][Cell] - Slope.Z * Turn[1][Cell]);
			Out[1][Cell] += Share * (Slope.Z * Turn[0][Cell] - Slope.X * Turn[2][Cell]);
			Out[2][Cell] += Share * (Slope.X * Turn[1][Cell] - Slope.Y * Turn[0][Cell]);
		}
	});
}

void FSLSmokeSolver::MakeSolenoidal()
{
	const int32 Layer = Size * Size;
	float* const U = Speed[0].GetData();
	float* const V = Speed[1].GetData();
	float* const W = Speed[2].GetData();
	float* const Source = Work[0].GetData();
	float* const Push = Pressure.GetData();
	FMemory::Memzero(Push, Pressure.Num() * sizeof(float));
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 Cell = At(1, Y, Z); Cell < At(Size - 1, Y, Z); ++Cell)
		{
			Source[Cell] = U[Cell + 1] - U[Cell] + V[Cell + Size] - V[Cell] + W[Cell + Layer] - W[Cell];
		}
	});
	// Gauss-Seidel auf einem Schachbrett: Jede Farbe liest nur die andere, deshalb dürfen alle Zeilen gleichzeitig laufen.
	constexpr int32 RoundCount = 32;
	constexpr float Overshoot = 1.8f;
	for (int32 Round = 0; Round < RoundCount * 2; ++Round)
	{
		ForRows([&](int32 Y, int32 Z)
		{
			for (int32 Cell = At(1 + ((Y + Z + Round) & 1), Y, Z); Cell < At(Size - 1, Y, Z); Cell += 2)
			{
				const float Around = Push[Cell - 1] + Push[Cell + 1] + Push[Cell - Size] + Push[Cell + Size] + Push[Cell - Layer] + Push[Cell + Layer];
				Push[Cell] += Overshoot * ((Around - Source[Cell]) / 6.0f - Push[Cell]);
			}
		});
	}
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 Cell = At(1, Y, Z); Cell < At(Size - 1, Y, Z); ++Cell)
		{
			U[Cell] -= Push[Cell] - Push[Cell - 1];
			V[Cell] -= Push[Cell] - Push[Cell - Size];
			W[Cell] -= Push[Cell] - Push[Cell - Layer];
		}
	});
}

void FSLSmokeSolver::Follow()
{
	TArray<FVector4f> Slices;
	Slices.Init(FVector4f(0.0f, 0.0f, 0.0f, 0.0f), Size);
	ParallelFor(Size, [&](int32 Z)
	{
		const int32 First = At(0, 0, Z);
		for (int32 Cell = First; Cell < First + Size * Size; ++Cell)
		{
			const float Weight = Smoke[Cell];
			Slices[Z] += FVector4f(Speed[0][Cell] * Weight, Speed[1][Cell] * Weight, Speed[2][Cell] * Weight, Weight);
		}
	});
	FVector4f Sum(0.0f, 0.0f, 0.0f, 0.0f);
	for (const FVector4f& Slice : Slices)
	{
		Sum += Slice;
	}
	if (Sum.W > 0.0f)
	{
		Travel = FVector3f(Sum.X / Sum.W, Sum.Y / Sum.W, Sum.Z / Sum.W);
	}
}

void FSLSmokeSolver::Carry(FField& Field, int32 WallAxis, float Keep)
{
	const int32 Layer = Size * Size;
	const float* const U = Flow[0].GetData();
	const float* const V = Flow[1].GetData();
	const float* const W = Flow[2].GetData();
	const float* const Old = Field.GetData();
	float* const Ahead = Work[0].GetData();
	float* const Result = Work[1].GetData();
	const auto GetMean = [](const float* Values, int32 Cell, int32 First, int32 Second)
	{
		return 0.25f * (Values[Cell] + Values[Cell + First] + Values[Cell + Second] + Values[Cell + First + Second]);
	};
	// Strömung an der Stelle, an der das Feld liegt: Mittel der Wände ringsum.
	const auto GetFlow = [&](int32 Cell)
	{
		switch (WallAxis)
		{
		case 0:
			return FVector3f(U[Cell], GetMean(V, Cell, -1, Size), GetMean(W, Cell, -1, Layer)) - Travel;
		case 1:
			return FVector3f(GetMean(U, Cell, -Size, 1), V[Cell], GetMean(W, Cell, -Size, Layer)) - Travel;
		case 2:
			return FVector3f(GetMean(U, Cell, -Layer, 1), GetMean(V, Cell, -Layer, Size), W[Cell]) - Travel;
		default:
			return FVector3f(0.5f * (U[Cell] + U[Cell + 1]), 0.5f * (V[Cell] + V[Cell + Size]), 0.5f * (W[Cell] + W[Cell + Layer])) - Travel;
		}
	};
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 X = 1; X < Size - 1; ++X)
		{
			const int32 Cell = At(X, Y, Z);
			const FVector3f Way = GetFlow(Cell);
			Ahead[Cell] = SampleCells(Old, Size, X - Way.X, Y - Way.Y, Z - Way.Z);
		}
	});
	const int32 EdgeCells = FMath::Max(Size / 10, 2);
	// Rückweg rechnen: Was dabei fehlt, hat das Mischen verschmiert. Die Hälfte davon kommt wieder dazu.
	ForRows([&](int32 Y, int32 Z)
	{
		for (int32 X = 1; X < Size - 1; ++X)
		{
			const int32 Cell = At(X, Y, Z);
			const FVector3f Way = GetFlow(Cell);
			const float Back = SampleCells(Ahead, Size, X + Way.X, Y + Way.Y, Z + Way.Z);
			const float Sharp = Ahead[Cell] + 0.5f * (Old[Cell] - Back);
			// Nie mehr oder weniger, als rund um die Herkunft wirklich da war, sonst schwingt es auf.
			const auto Inside = [this](float Place) { return FMath::Clamp(static_cast<int32>(Place), 0, Size - 2); };
			const int32 Origin = At(Inside(X - Way.X), Inside(Y - Way.Y), Inside(Z - Way.Z));
			float Least = Old[Origin];
			float Most = Least;
			for (const int32 Offset : { 1, Size, Size + 1, Layer, Layer + 1, Layer + Size, Layer + Size + 1 })
			{
				Least = FMath::Min(Least, Old[Origin + Offset]);
				Most = FMath::Max(Most, Old[Origin + Offset]);
			}
			// Zum Rand hin dünnt alles aus, sonst endete die Wolke dort wie abgeschnitten.
			const int32 ToEdge = FMath::Min3(FMath::Min(X, Size - 1 - X), FMath::Min(Y, Size - 1 - Y), FMath::Min(Z, Size - 1 - Z));
			const float Edge = ToEdge < EdgeCells ? 1.0f - 0.25f * FMath::Square(1.0f - static_cast<float>(ToEdge) / EdgeCells) : 1.0f;
			Result[Cell] = FMath::Clamp(Sharp, Least, Most) * Keep * Edge;
		}
	});
	// Der Rand bleibt 0, dort verlässt der Rauch den Würfel.
	Swap(Field, Work[1]);
	FMemory::Memzero(Work[1].GetData(), Work[1].Num() * sizeof(float));
	FMemory::Memzero(Work[0].GetData(), Work[0].Num() * sizeof(float));
}

double FSLSmokeSolver::GetDivergence() const
{
	const int32 Layer = Size * Size;
	double Sum = 0.0;
	double Weight = 0.0;
	for (int32 Z = 1; Z < Size - 1; ++Z)
	{
		for (int32 Y = 1; Y < Size - 1; ++Y)
		{
			for (int32 Cell = At(1, Y, Z); Cell < At(Size - 1, Y, Z); ++Cell)
			{
				Sum += FMath::Abs(Flow[0][Cell + 1] - Flow[0][Cell] + Flow[1][Cell + Size] - Flow[1][Cell] + Flow[2][Cell + Layer] - Flow[2][Cell]) * Smoke[Cell];
				Weight += Smoke[Cell];
			}
		}
	}
	return Weight > 0.0 ? Sum / Weight : 0.0;
}
