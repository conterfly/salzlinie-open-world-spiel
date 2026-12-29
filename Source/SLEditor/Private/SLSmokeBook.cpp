#include "SLSmokeBook.h"

#include "Async/ParallelFor.h"
#include "SLSmokeSolver.h"

namespace
{
	/** Ein Bildpunkt vor dem Verpacken. */
	struct FPuffPixel
	{
		FVector3f Side = FVector3f::ZeroVector;
		float Light = 0.0f;
		float Alpha = 0.0f;
		float Heat = 0.0f;
	};

	/** Ausschnitt des Würfels, den ein Bild zeigt. Er wächst mit der Wolke, sonst wäre sie am Anfang nur ein Punkt. */
	struct FPuffWindow
	{
		FVector3f Center = FVector3f::ZeroVector;
		float HalfSize = 0.0f;
	};

	/** Schwerpunkt und Ausdehnung einer Wolke in Zellen. */
	FPuffWindow MeasurePuff(const FSLSmokeSolver& Solver)
	{
		const int32 Size = Solver.GetSize();
		const TArray<float>& Smoke = Solver.GetSmoke();
		constexpr float Visible = 0.03f;
		FVector3f Low(static_cast<float>(Size));
		FVector3f High(0.0f);
		for (int32 Z = 0; Z < Size; ++Z)
		{
			for (int32 Y = 0; Y < Size; ++Y)
			{
				for (int32 X = 0; X < Size; ++X)
				{
					if (Smoke[X + Size * (Y + Size * Z)] > Visible)
					{
						const FVector3f Place(static_cast<float>(X), static_cast<float>(Y), static_cast<float>(Z));
						Low = FVector3f(FMath::Min(Low.X, Place.X), FMath::Min(Low.Y, Place.Y), FMath::Min(Low.Z, Place.Z));
						High = FVector3f(FMath::Max(High.X, Place.X), FMath::Max(High.Y, Place.Y), FMath::Max(High.Z, Place.Z));
					}
				}
			}
		}
		constexpr float Margin = 1.06f;
		return { (Low + High) * 0.5f, FMath::Max3(High.X - Low.X, High.Y - Low.Y, High.Z - Low.Z) * 0.5f * Margin + 2.0f };
	}

	/** Licht in jeder Zelle, wenn von allen sechs Seiten gleich viel kommt. */
	struct FPuffLight
	{
		/** Von rechts minus von links, von oben minus von unten, von vorn minus von hinten. */
		TArray<float> Side[3];

		/** Mittel aller sechs Seiten. */
		TArray<float> Mean;

		FPuffLight(const TArray<float>& Smoke, int32 Size, float Sigma)
		{
			const int32 CellCount = Size * Size * Size;
			for (TArray<float>& Field : Side)
			{
				Field.SetNumZeroed(CellCount);
			}
			Mean.SetNumZeroed(CellCount);
			// Achsen im Bild: rechts = X, oben = Z, nach vorn = -Y.
			AddAxis(Smoke, Size, Sigma, 1, Size, Size * Size, Side[0], 1.0f);
			AddAxis(Smoke, Size, Sigma, Size * Size, 1, Size, Side[1], 1.0f);
			AddAxis(Smoke, Size, Sigma, Size, 1, Size * Size, Side[2], -1.0f);
		}

	private:
		/** Step ist der Weg zur nächsten Zelle auf dieser Achse, StepA und StepB gehören zu den beiden anderen. */
		void AddAxis(const TArray<float>& Smoke, int32 Size, float Sigma, int32 Step, int32 StepA, int32 StepB, TArray<float>& OutSide, float Sign)
		{
			ParallelFor(Size, [&](int32 B)
			{
				for (int32 A = 0; A < Size; ++A)
				{
					const int32 First = A * StepA + B * StepB;
					float Total = 0.0f;
					for (int32 Index = 0; Index < Size; ++Index)
					{
						Total += Smoke[First + Index * Step];
					}
					float Before = 0.0f;
					for (int32 Index = 0; Index < Size; ++Index)
					{
						const int32 Cell = First + Index * Step;
						Before += Smoke[Cell] * 0.5f;
						const float FromLow = FMath::Exp(-Sigma * Before);
						const float FromHigh = FMath::Exp(-Sigma * (Total - Before));
						OutSide[Cell] = Sign * (FromHigh - FromLow);
						Mean[Cell] += (FromHigh + FromLow) / 6.0f;
						Before += Smoke[Cell] * 0.5f;
					}
				}
			});
		}
	};

	/** Mischt 27 Zellen mit weichen Gewichten (quadratischer B-Spline). Gerade Mischung ließe das Gitter durchscheinen. */
	float ReadCells(const TArray<float>& Field, int32 Size, const FVector3f& Place)
	{
		const FIntVector Cell(FMath::RoundToInt32(Place.X), FMath::RoundToInt32(Place.Y), FMath::RoundToInt32(Place.Z));
		if (Cell.X < 1 || Cell.Y < 1 || Cell.Z < 1 || Cell.X > Size - 2 || Cell.Y > Size - 2 || Cell.Z > Size - 2)
		{
			return 0.0f;
		}
		float Weights[3][3];
		for (int32 Axis = 0; Axis < 3; ++Axis)
		{
			const float In = Place[Axis] - Cell[Axis];
			Weights[Axis][0] = 0.5f * FMath::Square(0.5f - In);
			Weights[Axis][1] = 0.75f - In * In;
			Weights[Axis][2] = 0.5f * FMath::Square(0.5f + In);
		}
		const float* const Middle = Field.GetData() + Cell.X + Size * (Cell.Y + Size * Cell.Z);
		float Sum = 0.0f;
		for (int32 Z = 0; Z < 3; ++Z)
		{
			for (int32 Y = 0; Y < 3; ++Y)
			{
				const float* const Line = Middle + Size * (Y - 1 + Size * (Z - 1));
				Sum += Weights[2][Z] * Weights[1][Y] * (Weights[0][0] * Line[-1] + Weights[0][1] * Line[0] + Weights[0][2] * Line[1]);
			}
		}
		return Sum;
	}

	/** Blick von vorn, die Kamera schaut entlang +Y. ViewSigma: Wie dicht eine volle Zelle aussieht. */
	void DrawPuff(const FSLSmokeSolver& Solver, const FPuffWindow& Window, float ViewSigma, TArray<FPuffPixel>& OutPixels)
	{
		constexpr int32 Pixels = FSLSmokeBook::FramePixels;
		// Licht springt in dichtem Rauch viele Male weiter, deshalb kommt es tiefer hinein, als man hineinsieht.
		constexpr float LightShare = 0.45f;
		const int32 Size = Solver.GetSize();
		const TArray<float>& Smoke = Solver.GetSmoke();
		const TArray<float>& Heat = Solver.GetHeat();
		const FPuffLight Light(Smoke, Size, ViewSigma * LightShare);
		OutPixels.Reset();
		OutPixels.SetNum(Pixels * Pixels);
		ParallelFor(Pixels, [&](int32 Row)
		{
			for (int32 Column = 0; Column < Pixels; ++Column)
			{
				const FVector2f In((Column + 0.5f) / Pixels * 2.0f - 1.0f, 1.0f - (Row + 0.5f) / Pixels * 2.0f);
				FPuffPixel& Pixel = OutPixels[Column + Pixels * Row];
				float Clear = 1.0f;
				const int32 StepCount = FMath::CeilToInt32(Window.HalfSize * 2.0f);
				for (int32 Index = 0; Index < StepCount && Clear > 0.004f; ++Index)
				{
					const FVector3f Place = Window.Center + FVector3f(In.X * Window.HalfSize, Index + 0.5f - Window.HalfSize, In.Y * Window.HalfSize);
					const float Density = ReadCells(Smoke, Size, Place);
					if (Density < 0.002f)
					{
						continue;
					}
					const float Stopped = Clear * (1.0f - FMath::Exp(-ViewSigma * Density));
					for (int32 Axis = 0; Axis < 3; ++Axis)
					{
						Pixel.Side[Axis] += ReadCells(Light.Side[Axis], Size, Place) * Stopped;
					}
					Pixel.Light += ReadCells(Light.Mean, Size, Place) * Stopped;
					Pixel.Heat += ReadCells(Heat, Size, Place) * Stopped;
					Clear -= Stopped;
				}
				Pixel.Alpha = 1.0f - Clear;
				if (Pixel.Alpha > 0.0f)
				{
					Pixel.Side /= Pixel.Alpha;
					Pixel.Light /= Pixel.Alpha;
					Pixel.Heat /= Pixel.Alpha;
				}
				// Am Rand muss jedes Bild leer sein, sonst scheint das Nachbarbild durch.
				constexpr float EdgeStart = 0.9f;
				const float Edge = FMath::Max(FMath::Abs(In.X), FMath::Abs(In.Y));
				Pixel.Alpha *= FMath::Clamp((1.0f - Edge) / (1.0f - EdgeStart) - 0.12f, 0.0f, 1.0f);
			}
		});
	}

	uint8 PackByte(float Value01)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0f, 1.0f) * 255.0f));
	}

	/** Rechnet die Wolke und ruft Pack für jeden Bildpunkt jedes Bilds auf. */
	FImage MakeBook(const FSLSmokeRecipe& Recipe, float ViewSigma, TFunctionRef<FColor(const FPuffPixel&)> Pack)
	{
		constexpr int32 Pixels = FSLSmokeBook::FramePixels;
		constexpr int32 Side = Pixels * FSLSmokeBook::RowCount;
		FImage Image(Side, Side, ERawImageFormat::BGRA8, EGammaSpace::Linear);
		const TArrayView64<FColor> Colors = Image.AsBGRA8();
		FSLSmokeSolver Solver(Recipe, FSLSmokeBook::CellCount, FSLSmokeBook::FrameCount * FSLSmokeBook::StepsPerFrame);
		TArray<FPuffPixel> Drawn;
		FPuffWindow Window;
		for (int32 Frame = 0; Frame < FSLSmokeBook::FrameCount; ++Frame)
		{
			// Das erste Bild zeigt schon eine kleine Wolke.
			for (int32 Step = 0; Step < (Frame == 0 ? FSLSmokeBook::StepsPerFrame * 3 : FSLSmokeBook::StepsPerFrame); ++Step)
			{
				Solver.Step();
			}
			const FPuffWindow Measured = MeasurePuff(Solver);
			if (Frame == 0)
			{
				Window = Measured;
			}
			// Der Ausschnitt folgt träge, wird aber nie kleiner. Sonst zittert die Wolke.
			constexpr float FollowShare = 0.35f;
			Window.Center += (Measured.Center - Window.Center) * FollowShare;
			Window.HalfSize = FMath::Max(Window.HalfSize, Measured.HalfSize);
			DrawPuff(Solver, Window, ViewSigma, Drawn);
			const FIntPoint Corner(Frame % FSLSmokeBook::RowCount * Pixels, Frame / FSLSmokeBook::RowCount * Pixels);
			for (int32 Row = 0; Row < Pixels; ++Row)
			{
				for (int32 Column = 0; Column < Pixels; ++Column)
				{
					Colors[Corner.X + Column + static_cast<int64>(Corner.Y + Row) * Side] = Pack(Drawn[Column + Pixels * Row]);
				}
			}
		}
		return Image;
	}
}

FSLSmokeRecipe FSLSmokeBook::GetSmokeRecipe()
{
	return FSLSmokeRecipe();
}

FSLSmokeRecipe FSLSmokeBook::GetFireRecipe()
{
	FSLSmokeRecipe Recipe;
	Recipe.Seed = 77;
	Recipe.SourceRadius = 0.12;
	Recipe.SourceHeight = 0.45;
	Recipe.SourceTime = 0.14;
	Recipe.Jet = 1.2;
	Recipe.Stir = 1.6;
	Recipe.HeatKeep = 0.986;
	Recipe.SmokeKeep = 0.989;
	Recipe.Lift = 0.12;
	return Recipe;
}

FImage FSLSmokeBook::MakeSmoke()
{
	constexpr float ViewSigma = 0.13f;
	return MakeBook(GetSmokeRecipe(), ViewSigma, [](const FPuffPixel& Pixel)
	{
		return FColor(PackByte(0.5f + 0.5f * Pixel.Side.X), PackByte(0.5f + 0.5f * Pixel.Side.Y), PackByte(Pixel.Light), PackByte(Pixel.Alpha));
	});
}

FImage FSLSmokeBook::MakeFire()
{
	constexpr float ViewSigma = 0.12f;
	return MakeBook(GetFireRecipe(), ViewSigma, [](const FPuffPixel& Pixel)
	{
		return FColor(PackByte(Pixel.Heat), PackByte(Pixel.Alpha), PackByte(Pixel.Light), 255);
	});
}
