#include "SLGrassTracks.h"

static_assert((FSLGrassTracks::PixelCount & (FSLGrassTracks::PixelCount - 1)) == 0, "Wrap braucht eine Zweierpotenz");

namespace
{
	/** Ab so vielen Rechtecken ist ein ganzes Bild billiger. */
	constexpr int32 MaxChangeCount = 256;
}

FSLGrassTracks::FSLGrassTracks(double InSizeCm, double InRecoverSec)
	: SizeCm(FMath::Max(InSizeCm, 1.0))
	, RecoverSec(FMath::Max(InRecoverSec, 0.01))
	, CellCm(SizeCm / PixelCount)
{
	Pixels.Init(Never, PixelCount * PixelCount);
	// Das Render Target hat noch keinen Inhalt.
	Changes.Add(FIntRect(0, 0, PixelCount, PixelCount));
}

void FSLGrassTracks::MoveTo(const FVector2D& NewCenter)
{
	const FIntRect Before = GetWindow();
	Center = NewCenter;
	const FIntRect After = GetWindow();
	if (Before == After)
	{
		return;
	}
	const FIntPoint Shift = After.Min - Before.Min;
	if (FMath::Abs(Shift.X) >= PixelCount || FMath::Abs(Shift.Y) >= PixelCount)
	{
		Clear(After);
		return;
	}
	// Streifen, die neu ins Quadrat kommen: erst die Spalten in voller Höhe, dann die Zeilen.
	if (Shift.X != 0)
	{
		const int32 From = Shift.X > 0 ? Before.Max.X : After.Min.X;
		Clear(FIntRect(From, After.Min.Y, From + FMath::Abs(Shift.X), After.Max.Y));
	}
	if (Shift.Y != 0)
	{
		const int32 From = Shift.Y > 0 ? Before.Max.Y : After.Min.Y;
		Clear(FIntRect(After.Min.X, From, After.Max.X, From + FMath::Abs(Shift.Y)));
	}
}

void FSLGrassTracks::Press(const FVector2D& Place, double RadiusCm, double NowSec)
{
	const FIntPoint Low = GetCell(Place - FVector2D(RadiusCm, RadiusCm));
	const FIntPoint High = GetCell(Place + FVector2D(RadiusCm, RadiusCm));
	FIntRect Cells(Low, High + FIntPoint(1, 1));
	Cells.Clip(GetWindow());
	if (RadiusCm <= 0.0 || Cells.Width() <= 0 || Cells.Height() <= 0)
	{
		return;
	}
	bool bChanged = false;
	for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
	{
		for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
		{
			const FVector2D Middle((X + 0.5) * CellCm, (Y + 0.5) * CellCm);
			const double Edge01 = FVector2D::Distance(Middle, Place) / RadiusCm;
			if (Edge01 >= 1.0)
			{
				continue;
			}
			// Ein halb gedrückter Halm ist so weit wie einer, der vor der halben Zeit ganz unten war.
			const double Bend01 = 1.0 - Edge01 * Edge01;
			const float Step = static_cast<float>(GetClock(NowSec) - (1.0 - Bend01));
			float& Pixel = Pixels[Wrap(Y) * PixelCount + Wrap(X)];
			bChanged |= Step > Pixel;
			Pixel = FMath::Max(Pixel, Step);
		}
	}
	if (bChanged)
	{
		AddChange(Cells);
	}
}

void FSLGrassTracks::PressBox(const FTransform& Frame, const FBox& Local, double RadiusCm, double NowSec)
{
	if (!Local.IsValid || RadiusCm <= 0.0)
	{
		return;
	}
	// Kreise im Abstand eines Radius überlappen so weit, dass dazwischen kein Halm stehen bleibt.
	const FVector Half = (Local.GetExtent() * Frame.GetScale3D().GetAbs() - FVector(RadiusCm)).ComponentMax(FVector::ZeroVector);
	const FVector Middle = Frame.TransformPosition(Local.GetCenter());
	const FVector AxisX = Frame.GetRotation().GetAxisX();
	const FVector AxisY = Frame.GetRotation().GetAxisY();
	const int32 StepsX = FMath::CeilToInt32(2.0 * Half.X / RadiusCm);
	const int32 StepsY = FMath::CeilToInt32(2.0 * Half.Y / RadiusCm);
	for (int32 Y = 0; Y <= StepsY; ++Y)
	{
		for (int32 X = 0; X <= StepsX; ++X)
		{
			const double AlongX = StepsX > 0 ? Half.X * (2.0 * X / StepsX - 1.0) : 0.0;
			const double AlongY = StepsY > 0 ? Half.Y * (2.0 * Y / StepsY - 1.0) : 0.0;
			Press(FVector2D(Middle + AxisX * AlongX + AxisY * AlongY), RadiusCm, NowSec);
		}
	}
}

double FSLGrassTracks::GetBend01(const FVector2D& Place, double NowSec) const
{
	const FIntPoint Cell = GetCell(Place);
	if (!GetWindow().Contains(Cell))
	{
		return 0.0;
	}
	return FMath::Clamp(1.0 - (GetClock(NowSec) - Pixels[Wrap(Cell.Y) * PixelCount + Wrap(Cell.X)]), 0.0, 1.0);
}

TArray<FIntRect> FSLGrassTracks::TakeChanges()
{
	if (Changes.Num() > MaxChangeCount)
	{
		Changes = { FIntRect(0, 0, PixelCount, PixelCount) };
	}
	TArray<FIntRect> Taken = MoveTemp(Changes);
	Changes.Reset();
	return Taken;
}

FIntPoint FSLGrassTracks::GetCell(const FVector2D& Place) const
{
	return FIntPoint(FMath::FloorToInt32(Place.X / CellCm), FMath::FloorToInt32(Place.Y / CellCm));
}

FIntRect FSLGrassTracks::GetWindow() const
{
	const FIntPoint Low = GetCell(Center) - FIntPoint(PixelCount / 2, PixelCount / 2);
	return FIntRect(Low, Low + FIntPoint(PixelCount, PixelCount));
}

void FSLGrassTracks::Clear(const FIntRect& Cells)
{
	for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
	{
		for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
		{
			Pixels[Wrap(Y) * PixelCount + Wrap(X)] = Never;
		}
	}
	AddChange(Cells);
}

void FSLGrassTracks::AddChange(const FIntRect& Cells)
{
	const auto Split = [](int32 Min, int32 Max, TArray<FIntPoint, TInlineAllocator<2>>& OutParts)
	{
		const int32 Start = Wrap(Min);
		const int32 End = Start + (Max - Min);
		OutParts.Add(FIntPoint(Start, FMath::Min(End, PixelCount)));
		if (End > PixelCount)
		{
			OutParts.Add(FIntPoint(0, End - PixelCount));
		}
	};
	TArray<FIntPoint, TInlineAllocator<2>> Columns;
	TArray<FIntPoint, TInlineAllocator<2>> Rows;
	Split(Cells.Min.X, Cells.Max.X, Columns);
	Split(Cells.Min.Y, Cells.Max.Y, Rows);
	for (const FIntPoint& Row : Rows)
	{
		for (const FIntPoint& Column : Columns)
		{
			Changes.Add(FIntRect(Column.X, Row.X, Column.Y, Row.Y));
		}
	}
}
