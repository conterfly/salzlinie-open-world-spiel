#include "SLSkyImages.h"

#include "Async/ParallelFor.h"

namespace
{
	/** Zufall und Rauschen nur für den Himmel. Alles wiederholt sich nach Period Zellen. */
	struct FSkyNoise
	{
		static int32 Repeat(int32 Cell, int32 Period)
		{
			return ((Cell % Period) + Period) % Period;
		}

		static uint32 Hash(int32 X, int32 Y, int32 Z, uint32 Salt)
		{
			uint32 Value = static_cast<uint32>(X) * 374761393u + static_cast<uint32>(Y) * 668265263u + static_cast<uint32>(Z) * 1440662683u + Salt * 2654435761u;
			Value = (Value ^ (Value >> 13)) * 1274126177u;
			Value = (Value ^ (Value >> 15)) * 2246822519u;
			return Value ^ (Value >> 16);
		}

		/** 0 bis 1. */
		static double Random(int32 X, int32 Y, int32 Z, uint32 Salt)
		{
			return (Hash(X, Y, Z, Salt) & 0xFFFFFFu) / static_cast<double>(0xFFFFFFu);
		}

		static double Fade(double Alpha)
		{
			return Alpha * Alpha * Alpha * (Alpha * (Alpha * 6.0 - 15.0) + 10.0);
		}

		/** Richtung zu einer der zwölf Kanten eines Würfels, malgenommen mit dem Abstand. */
		static double Slope(uint32 Bits, double X, double Y, double Z)
		{
			const uint32 Edge = Bits % 12u;
			const double First = Edge < 8u ? X : Y;
			const double Second = Edge < 4u ? Y : Z;
			return ((Bits & 0x100u) != 0u ? First : -First) + ((Bits & 0x200u) != 0u ? Second : -Second);
		}

		/** Weiche Schlieren, etwa -1 bis 1. */
		static double Smooth(const FVector& At, int32 Period, uint32 Salt)
		{
			const FIntVector Cell(FMath::FloorToInt32(At.X), FMath::FloorToInt32(At.Y), FMath::FloorToInt32(At.Z));
			const FVector In = At - FVector(Cell);
			const auto Corner = [&](int32 X, int32 Y, int32 Z)
			{
				return Slope(Hash(Repeat(Cell.X + X, Period), Repeat(Cell.Y + Y, Period), Repeat(Cell.Z + Z, Period), Salt), In.X - X, In.Y - Y, In.Z - Z);
			};
			const double AlphaX = Fade(In.X);
			const double AlphaY = Fade(In.Y);
			const auto Layer = [&](int32 Z)
			{
				return FMath::Lerp(FMath::Lerp(Corner(0, 0, Z), Corner(1, 0, Z), AlphaX), FMath::Lerp(Corner(0, 1, Z), Corner(1, 1, Z), AlphaX), AlphaY);
			};
			return FMath::Lerp(Layer(0), Layer(1), Fade(In.Z));
		}

		/** Mehrere Stufen, jede halb so stark und doppelt so fein. At läuft von 0 bis 1 über das ganze Bild. */
		static double SmoothSum(const FVector& At, int32 CellCount, int32 LevelCount, uint32 Salt)
		{
			double Sum = 0.0;
			double Weight = 1.0;
			for (int32 Level = 0; Level < LevelCount; ++Level)
			{
				const int32 Period = CellCount << Level;
				Sum += Weight * Smooth(At * Period, Period, Salt + Level);
				Weight *= 0.5;
			}
			return Sum;
		}

		/** Runde Blasen: 1 in ihrer Mitte, 0 dazwischen. */
		static double Bubbles(const FVector& At, int32 Period, uint32 Salt)
		{
			const FIntVector Cell(FMath::FloorToInt32(At.X), FMath::FloorToInt32(At.Y), FMath::FloorToInt32(At.Z));
			double Nearest = 1.0;
			for (int32 Z = Cell.Z - 1; Z <= Cell.Z + 1; ++Z)
			{
				for (int32 Y = Cell.Y - 1; Y <= Cell.Y + 1; ++Y)
				{
					for (int32 X = Cell.X - 1; X <= Cell.X + 1; ++X)
					{
						const uint32 Bits = Hash(Repeat(X, Period), Repeat(Y, Period), Repeat(Z, Period), Salt);
						const FVector Center(X + (Bits & 0x3FFu) / 1023.0, Y + ((Bits >> 10) & 0x3FFu) / 1023.0, Z + ((Bits >> 20) & 0x3FFu) / 1023.0);
						Nearest = FMath::Min(Nearest, FVector::DistSquared(At, Center));
					}
				}
			}
			return 1.0 - FMath::Sqrt(Nearest);
		}
	};

	uint8 ToSkyByte(double Value01)
	{
		return static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value01, 0.0, 1.0) * 255.0));
	}

	/** Verteilt die Werte gleichmäßig auf 0 bis 255, die Reihenfolge bleibt. */
	TArray<uint8> SpreadEvenly(const TArray<float>& Values)
	{
		TArray<int32> Order;
		Order.SetNum(Values.Num());
		for (int32 Index = 0; Index < Values.Num(); ++Index)
		{
			Order[Index] = Index;
		}
		// Bei gleichen Werten entscheidet die Stelle, damit das Ergebnis auf jedem Rechner dasselbe ist.
		Order.Sort([&Values](int32 A, int32 B) { return Values[A] != Values[B] ? Values[A] < Values[B] : A < B; });
		TArray<uint8> Bytes;
		Bytes.SetNum(Values.Num());
		for (int32 Rank = 0; Rank < Order.Num(); ++Rank)
		{
			Bytes[Order[Rank]] = ToSkyByte((Rank + 0.5) / Order.Num());
		}
		return Bytes;
	}
}

TArray<FColor> FSLSkyImages::MakeWeather(int32 Size)
{
	struct FChannel
	{
		/** Wolkenfelder je Kante. */
		int32 CellCount;
		int32 LevelCount;
		uint32 Salt;
	};
	// Unten Haufen, in der Mitte kleine Felder, oben große, weiche Schleier
	constexpr FChannel Channels[] = { { 13, 4, 1 }, { 12, 3, 101 }, { 5, 3, 201 } };

	constexpr int32 ChannelCount = UE_ARRAY_COUNT(Channels);

	TArray<uint8> Bytes[ChannelCount];
	for (int32 Index = 0; Index < ChannelCount; ++Index)
	{
		const FChannel& Channel = Channels[Index];
		TArray<float> Values;
		Values.SetNum(Size * Size);
		ParallelFor(Size, [&Values, &Channel, Size](int32 Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const FVector At((X + 0.5) / Size, (Y + 0.5) / Size, 0.3 / Channel.CellCount);
				Values[Y * Size + X] = static_cast<float>(FSkyNoise::SmoothSum(At, Channel.CellCount, Channel.LevelCount, Channel.Salt));
			}
		});
		Bytes[Index] = SpreadEvenly(Values);
	}

	TArray<FColor> Pixels;
	Pixels.Reserve(Size * Size);
	for (int32 Index = 0; Index < Size * Size; ++Index)
	{
		Pixels.Add(FColor(Bytes[0][Index], Bytes[1][Index], Bytes[2][Index], 255));
	}
	return Pixels;
}

TArray<uint8> FSLSkyImages::MakeCloudNoise(int32 Size, int32 CellCount, uint32 Salt)
{
	const int32 Count = Size * Size * Size;
	TArray<float> Values;
	Values.SetNum(Count);
	ParallelFor(Size, [&Values, Size, CellCount, Salt](int32 Z)
	{
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const FVector At((X + 0.5) / Size, (Y + 0.5) / Size, (Z + 0.5) / Size);
				double Round = 0.0;
				double Weight = 0.5;
				for (int32 Level = 0; Level < 3; ++Level)
				{
					Round += Weight * FSkyNoise::Bubbles(At * (CellCount << Level), CellCount << Level, Salt + 10 * Level);
					Weight *= 0.65;
				}
				const double Streaks = FSkyNoise::SmoothSum(At, CellCount, 2, Salt + 5);
				Values[(Z * Size + Y) * Size + X] = static_cast<float>(Round + 0.25 * Streaks);
			}
		}
	});

	double Sum = 0.0;
	double SquareSum = 0.0;
	for (const float Value : Values)
	{
		Sum += Value;
		SquareSum += static_cast<double>(Value) * Value;
	}
	const double Mean = Sum / Count;
	const double Spread = FMath::Sqrt(SquareSum / Count - Mean * Mean);

	// Zweieinhalb Streuungen nach jeder Seite passen in 0 bis 1, nur jeder achtzigste Wert wird abgeschnitten.
	constexpr double SpreadCount = 5.0;
	TArray<uint8> Bytes;
	Bytes.Reserve(Count);
	for (const float Value : Values)
	{
		Bytes.Add(ToSkyByte(0.5 + (Value - Mean) / (SpreadCount * Spread)));
	}
	return Bytes;
}

TArray<uint8> FSLSkyImages::HalveVoxels(const TArray<uint8>& Voxels, int32 Size)
{
	TArray<uint8> Half;
	Half.Reserve(Voxels.Num() / 8);
	for (int32 Z = 0; Z < Size; Z += 2)
	{
		for (int32 Y = 0; Y < Size; Y += 2)
		{
			for (int32 X = 0; X < Size; X += 2)
			{
				int32 Sum = 0;
				for (int32 Corner = 0; Corner < 8; ++Corner)
				{
					Sum += Voxels[((Z + (Corner >> 2)) * Size + Y + ((Corner >> 1) & 1)) * Size + X + (Corner & 1)];
				}
				Half.Add(static_cast<uint8>((Sum + 4) / 8));
			}
		}
	}
	return Half;
}

FVector FSLSkyImages::GetSkyDirection(double AscensionDeg, double DeclinationDeg)
{
	const double AscensionRad = FMath::DegreesToRadians(AscensionDeg);
	const double DeclinationRad = FMath::DegreesToRadians(DeclinationDeg);
	return FVector(FMath::Cos(DeclinationRad) * FMath::Cos(AscensionRad), -FMath::Cos(DeclinationRad) * FMath::Sin(AscensionRad), FMath::Sin(DeclinationRad));
}

FImage FSLSkyImages::MakeMilkyWay()
{
	constexpr int32 Width = 1024;
	constexpr int32 Height = 512;
	// Nordpol und Mitte der Milchstraße
	const FVector Pole = GetSkyDirection(192.859, 27.128);
	const FVector Center = GetSkyDirection(266.405, -28.936);

	FImage Image(Width, Height, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const TArrayView64<FColor> Pixels = Image.AsBGRA8();
	ParallelFor(Height, [&](int32 Y)
	{
		for (int32 X = 0; X < Width; ++X)
		{
			const FVector Direction = GetSkyDirection((X + 0.5) / Width * 360.0, 90.0 - (Y + 0.5) / Height * 180.0);
			const double FromBandDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Clamp(FVector::DotProduct(Direction, Pole), -1.0, 1.0)));
			const double FromCenterDeg = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Direction, Center), -1.0, 1.0)));
			// Auf der Kugel gemessen, deshalb ohne Naht und ohne Verzerrung an den Polen.
			const FVector At = (Direction + FVector::OneVector) * 0.5;
			const double Patches = FSkyNoise::SmoothSum(At, 9, 5, 301);
			const double Lanes = FSkyNoise::SmoothSum(At, 6, 5, 401);

			const double Toward = 0.5 + 0.5 * FMath::Cos(FMath::DegreesToRadians(FromCenterDeg));
			const double Band = FMath::Exp(-FMath::Square(FromBandDeg / FMath::Lerp(6.0, 11.0, Toward))) * FMath::Lerp(0.22, 0.6, Toward * Toward);
			const double Bulge = 0.55 * FMath::Exp(-FMath::Square(FromCenterDeg / 14.0));
			// Dunkle Staubwolken teilen das Band der Länge nach.
			const double Dust = 0.75 * Toward * FMath::Exp(-FMath::Square((FromBandDeg - 6.0 * Lanes) / 3.0));
			const double Glow = FMath::Clamp((Band + Bulge) * (1.0 + 0.9 * Patches) * (1.0 - Dust), 0.0, 1.0);
			const double Warm = 0.25 * Bulge / (Band + Bulge + 0.01);
			Pixels[Y * Width + X] = FLinearColor(static_cast<float>(Glow), static_cast<float>(Glow * (0.95 - 0.4 * Warm)), static_cast<float>(Glow * (1.0 - Warm))).ToFColorSRGB();
		}
	});
	return Image;
}

FImage FSLSkyImages::MakeMoon()
{
	constexpr int32 Size = 256;
	constexpr int32 CraterCount = 260;
	struct FCrater
	{
		FVector Center;
		double Radius;
	};
	TArray<FCrater> Craters;
	for (int32 Index = 0; Index < CraterCount; ++Index)
	{
		// Gleichmäßig auf der Kugel. Viele kleine, wenige große
		const double Height = 2.0 * FSkyNoise::Random(Index, 0, 0, 501) - 1.0;
		const double Angle = UE_DOUBLE_TWO_PI * FSkyNoise::Random(Index, 1, 0, 501);
		const double Ring = FMath::Sqrt(1.0 - Height * Height);
		const double Radius = 0.018 + 0.09 * FMath::Pow(FSkyNoise::Random(Index, 2, 0, 501), 5.0);
		Craters.Add({ FVector(Ring * FMath::Cos(Angle), Ring * FMath::Sin(Angle), Height), Radius });
	}

	FImage Image(Size, Size, ERawImageFormat::BGRA8, EGammaSpace::sRGB);
	const TArrayView64<FColor> Pixels = Image.AsBGRA8();
	ParallelFor(Size, [&Pixels, &Craters](int32 Y)
	{
		for (int32 X = 0; X < Size; ++X)
		{
			// Punkt auf der Kugel, X nach rechts, Y nach oben, Z zum Betrachter. Außerhalb gilt der Rand weiter.
			FVector Point(2.0 * (X + 0.5) / Size - 1.0, 1.0 - 2.0 * (Y + 0.5) / Size, 0.0);
			const double FromCenter = Point.Size();
			Point /= FMath::Max(1.0, FromCenter);
			Point.Z = FMath::Sqrt(FMath::Max(0.0, 1.0 - Point.SizeSquared()));

			const FVector At = (Point + FVector::OneVector) * 0.5;
			const double Rough = FSkyNoise::SmoothSum(At, 12, 4, 601);
			// Die dunklen Ebenen liegen gehäuft in der oberen linken Hälfte.
			const double Plain = FMath::SmoothStep(0.0, 0.25, FSkyNoise::SmoothSum(At, 3, 4, 701) + 0.22 * (Point.Y - 0.6 * Point.X));
			double Brightness = FMath::Lerp(0.82, 0.42, Plain) + 0.09 * Rough;
			for (const FCrater& Crater : Craters)
			{
				const double Distance = FVector::Distance(Point, Crater.Center) / Crater.Radius;
				if (Distance < 1.6)
				{
					// Heller Wall um einen dunkleren Boden
					Brightness += 0.16 * FMath::Exp(-FMath::Square((Distance - 1.0) / 0.22)) - 0.10 * (1.0 - FMath::SmoothStep(0.5, 0.95, Distance));
				}
			}
			const uint8 Value = ToSkyByte(FMath::Clamp(Brightness, 0.12, 1.0));
			Pixels[Y * Size + X] = FColor(Value, Value, Value, 255);
		}
	});
	return Image;
}
