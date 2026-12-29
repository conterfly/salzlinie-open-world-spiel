#include "SLPrintMap.h"

namespace
{
	/** Ein Durchgang durch das ganze Bild dauert so lange. So ändern sich je Bild nur wenige Zeilen. */
	constexpr double PassLengthSec = 2.0;

	constexpr int32 LevelShift = 5;
	constexpr int32 StainMask = (1 << LevelShift) - 1;
	constexpr int32 RubberSteps = 15;
	constexpr int32 FirstMud = RubberSteps + 1;
	constexpr int32 MudSteps = StainMask - RubberSteps;

	int32 GetLevel(double HeightCm)
	{
		return FMath::FloorToInt32(HeightCm / FSLPrintMap::LevelCm) & (FSLPrintMap::LevelCount - 1);
	}

	/** Nachbarn zählen mit, sonst risse eine Spur am Hang an jeder Grenze ab. */
	bool IsSameLevel(int32 A, int32 B)
	{
		const int32 Away = FMath::Abs(A - B);
		return FMath::Min(Away, FSLPrintMap::LevelCount - Away) <= 1;
	}

	/** Kräftigkeit eines Flecks, egal woraus er ist. */
	double GetStain01(int32 Stain)
	{
		return Stain >= FirstMud ? static_cast<double>(Stain - RubberSteps) / MudSteps : static_cast<double>(Stain) / RubberSteps;
	}

	/** 1 innerhalb der Ellipse, zum Rand hin weich auf 0. */
	double GetEllipse01(double Along, double Across, double HalfLength, double HalfWidth)
	{
		const double Edge = FMath::Sqrt(FMath::Square(Along / HalfLength) + FMath::Square(Across / HalfWidth));
		constexpr double SoftFrom = 0.75;
		constexpr double SoftTo = 1.05;
		return 1.0 - FMath::SmoothStep(SoftFrom, SoftTo, Edge);
	}

	/** Nimmt ganze Schritte aus dem Vorrat. */
	int32 TakeSteps(double& InOutRest, double Amount)
	{
		InOutRest += Amount;
		constexpr double MaxSteps = 255.0;
		const int32 Steps = FMath::FloorToInt32(FMath::Min(InOutRest, MaxSteps));
		InOutRest = FMath::Min(InOutRest, MaxSteps) - Steps;
		return Steps;
	}
}

FSLPrintMap::FSLPrintMap()
	: Map(PixelCount, SizeCm, FSLPrintPixel())
	, UsedRows(false, PixelCount)
{
}

void FSLPrintMap::Stamp(const FVector2D& Min, const FVector2D& Max, double HeightCm, const FSLPrintLook& Look, TFunctionRef<double(const FVector2D&)> GetShare01)
{
	FIntRect Cells(Map.GetCell(Min), Map.GetCell(Max) + FIntPoint(1, 1));
	Cells.Clip(Map.GetWindow());
	if (Cells.Width() <= 0 || Cells.Height() <= 0)
	{
		return;
	}
	const int32 Level = GetLevel(HeightCm);
	const bool bMud = Look.Mud01 > Look.Rubber01;
	const double Stain01 = FMath::Clamp(FMath::Max(Look.Mud01, Look.Rubber01), 0.0, 1.0);
	bool bChanged = false;
	for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
	{
		for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
		{
			const FIntPoint Cell(X, Y);
			const double Share01 = GetShare01(Map.GetCellCenter(Cell));
			if (Share01 <= 0.0)
			{
				continue;
			}
			constexpr double MaxByte = 255.0;
			const uint8 Depth = static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Look.DepthCm * Share01 / DepthStepCm, 0.0, MaxByte)));
			const int32 Steps = FMath::RoundToInt32(Stain01 * Share01 * (bMud ? MudSteps : RubberSteps));
			if (Depth == 0 && Steps == 0)
			{
				continue;
			}
			FSLPrintPixel& Pixel = Map.At(Cell);
			// Was in einem anderen Stockwerk lag, sieht hier niemand mehr. Der neue Abdruck gewinnt.
			const bool bSameLevel = IsSameLevel(Pixel.Mark >> LevelShift, Level);
			const int32 OldStain = bSameLevel ? Pixel.Mark & StainMask : 0;
			const int32 NewStain = Steps > 0 ? Steps + (bMud ? RubberSteps : 0) : 0;
			const int32 Stain = GetStain01(NewStain) >= GetStain01(OldStain) ? NewStain : OldStain;
			Pixel.Depth = FMath::Max(bSameLevel ? Pixel.Depth : static_cast<uint8>(0), Depth);
			Pixel.Mark = static_cast<uint8>((Level << LevelShift) | Stain);
			UsedRows[Y & (PixelCount - 1)] = true;
			bChanged = true;
		}
	}
	if (bChanged)
	{
		Map.AddChange(Cells);
	}
}

void FSLPrintMap::StampTire(const FVector& From, const FVector& To, double WidthCm, double RolledCm, const FSLPrintLook& Look)
{
	const FVector2D Start(From);
	const FVector2D Way = FVector2D(To) - Start;
	const double WayCm = Way.Size();
	const double HalfCm = WidthCm / 2.0;
	if (HalfCm <= 0.0 || WayCm <= UE_DOUBLE_SMALL_NUMBER)
	{
		return;
	}
	const FVector2D Along = Way / WayCm;
	const FVector2D Side(-Along.Y, Along.X);
	const FVector2D Reach(HalfCm, HalfCm);
	Stamp(FVector2D::Min(Start, FVector2D(To)) - Reach, FVector2D::Max(Start, FVector2D(To)) + Reach, To.Z, Look, [&Start, &Along, &Side, WayCm, HalfCm, RolledCm](const FVector2D& Place)
	{
		const FVector2D Offset = Place - Start;
		const double Ahead = FVector2D::DotProduct(Offset, Along);
		const double Across = FMath::Abs(FVector2D::DotProduct(Offset, Side));
		// Die Enden sind rund, so bleibt in Kurven keine Lücke zwischen zwei Stücken.
		const double Past = FMath::Max3(-Ahead, Ahead - WayCm, 0.0);
		const double Edge01 = FMath::Sqrt(Past * Past + Across * Across) / HalfCm;
		constexpr double FlatShare01 = 0.8;
		const double Shape01 = 1.0 - FMath::SmoothStep(FlatShare01, 1.0, Edge01);
		// Stollen in Pfeilform.
		constexpr double BarCm = 9.0;
		constexpr double ArrowShare = 0.7;
		constexpr double GrooveShare01 = 0.35;
		const double Phase = (RolledCm + Ahead + ArrowShare * Across) / BarCm;
		return Shape01 * (1.0 - GrooveShare01 * (0.5 + 0.5 * FMath::Sin(UE_DOUBLE_TWO_PI * Phase)));
	});
}

void FSLPrintMap::StampFoot(const FVector& Place, const FVector& Forward, double LengthCm, bool bLeft, const FSLPrintLook& Look)
{
	const FVector2D Along = FVector2D(Forward).GetSafeNormal();
	if (LengthCm <= 0.0 || Along.IsZero())
	{
		return;
	}
	// Zeigt beim linken wie beim rechten Fuß nach außen.
	const FVector2D Out = (bLeft ? -1.0 : 1.0) * FVector2D(-Along.Y, Along.X);
	const FVector2D Middle(Place);
	const FVector2D Reach(LengthCm * 0.55, LengthCm * 0.55);
	Stamp(Middle - Reach, Middle + Reach, Place.Z, Look, [&Middle, &Along, &Out, LengthCm](const FVector2D& Point)
	{
		// Alle Maße als Anteil der Länge der Sohle.
		const double Ahead = FVector2D::DotProduct(Point - Middle, Along) / LengthCm;
		const double Across = FVector2D::DotProduct(Point - Middle, Out) / LengthCm;
		const double Ball01 = GetEllipse01(Ahead - 0.19, Across + 0.01, 0.31, 0.18);
		const double Heel01 = GetEllipse01(Ahead + 0.34, Across, 0.16, 0.125);
		// Über dem Mittelfuß liegt wenig Gewicht, und er berührt den Boden nur außen.
		constexpr double ArchWeight01 = 0.55;
		const double Arch01 = ArchWeight01 * GetEllipse01(Ahead + 0.1, Across - 0.05, 0.24, 0.085);
		return FMath::Max3(Ball01, Heel01, Arch01);
	});
}

void FSLPrintMap::Advance(double Seconds, const FSLPrintFading& Fading)
{
	if (!ensureMsgf(FMath::IsFinite(Seconds) && Seconds >= 0.0, TEXT("Spuren verblassen nur vorwaerts, nicht um %f s"), Seconds))
	{
		return;
	}
	PassSec += Seconds;
	// Nach dem Schlafen oder im Ladebild fehlt viel Zeit auf einmal. Zwei ganze Durchgänge holen alles nach.
	const int64 RowsDue = FMath::CeilToInt64(PixelCount * Seconds / PassLengthSec);
	for (int32 Left = static_cast<int32>(FMath::Min<int64>(RowsDue, 2 * PixelCount)); Left > 0; --Left)
	{
		if (NextRow == 0)
		{
			StartPass(Fading);
		}
		if (UsedRows[NextRow])
		{
			UsedRows[NextRow] = FadeRow(NextRow);
		}
		NextRow = (NextRow + 1) % PixelCount;
	}
}

void FSLPrintMap::StartPass(const FSLPrintFading& Fading)
{
	Fade.Depth = TakeSteps(DepthRest, PassSec / FMath::Max(Fading.DepthSec, 1.0) * DeepCm / DepthStepCm);
	Fade.Mud = TakeSteps(MudRest, PassSec / FMath::Max(Fading.MudSec, 1.0) * MudSteps);
	Fade.Rubber = TakeSteps(RubberRest, PassSec / FMath::Max(Fading.RubberSec, 1.0) * RubberSteps);
	PassSec = 0.0;
}

bool FSLPrintMap::FadeRow(int32 Row)
{
	if (Fade.Depth == 0 && Fade.Mud == 0 && Fade.Rubber == 0)
	{
		return true;
	}
	bool bUsed = false;
	bool bChanged = false;
	for (FSLPrintPixel& Pixel : Map.GetRow(Row))
	{
		const int32 Stain = Pixel.Mark & StainMask;
		if (Pixel.Depth == 0 && Stain == 0)
		{
			continue;
		}
		const int32 NewStain = Stain >= FirstMud
			? (Stain - Fade.Mud >= FirstMud ? Stain - Fade.Mud : 0)
			: FMath::Max(Stain - Fade.Rubber, 0);
		const uint8 NewDepth = static_cast<uint8>(FMath::Max(Pixel.Depth - Fade.Depth, 0));
		bChanged |= NewStain != Stain || NewDepth != Pixel.Depth;
		bUsed |= NewStain != 0 || NewDepth != 0;
		Pixel.Depth = NewDepth;
		Pixel.Mark = static_cast<uint8>((Pixel.Mark & ~StainMask) | NewStain);
	}
	if (bChanged)
	{
		Map.AddRowChange(Row);
	}
	return bUsed;
}

FSLPrintPixel FSLPrintMap::Read(const FVector& Place) const
{
	const FSLPrintPixel Pixel = Map.Find(Map.GetCell(FVector2D(Place)));
	return IsSameLevel(Pixel.Mark >> LevelShift, GetLevel(Place.Z)) ? Pixel : FSLPrintPixel();
}

double FSLPrintMap::GetDepthCm(const FVector& Place) const
{
	return Read(Place).Depth * DepthStepCm;
}

double FSLPrintMap::GetMud01(const FVector& Place) const
{
	const int32 Stain = Read(Place).Mark & StainMask;
	return Stain >= FirstMud ? GetStain01(Stain) : 0.0;
}

double FSLPrintMap::GetRubber01(const FVector& Place) const
{
	const int32 Stain = Read(Place).Mark & StainMask;
	return Stain < FirstMud ? GetStain01(Stain) : 0.0;
}
