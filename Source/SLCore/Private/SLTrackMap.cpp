#include "SLTrackMap.h"

FSLTrackMap::FSLTrackMap(double SizeCm, double InRecoverSec)
	: Map(PixelCount, SizeCm, Never)
	, RecoverSec(FMath::Max(InRecoverSec, 0.01))
{
}

void FSLTrackMap::MoveTo(const FVector2D& NewCenter)
{
	Map.MoveTo(NewCenter);
}

void FSLTrackMap::Press(const FVector2D& Place, double RadiusCm, double NowSec)
{
	PressLine(Place, Place, RadiusCm, NowSec);
}

void FSLTrackMap::PressLine(const FVector2D& From, const FVector2D& To, double RadiusCm, double NowSec)
{
	const FVector2D Radius(RadiusCm, RadiusCm);
	FIntRect Cells(Map.GetCell(FVector2D::Min(From, To) - Radius), Map.GetCell(FVector2D::Max(From, To) + Radius) + FIntPoint(1, 1));
	Cells.Clip(Map.GetWindow());
	if (RadiusCm <= 0.0 || Cells.Width() <= 0 || Cells.Height() <= 0)
	{
		return;
	}
	const FVector2D Along = To - From;
	const double LengthSquared = Along.SizeSquared();
	bool bChanged = false;
	for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
	{
		for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
		{
			const FIntPoint Cell(X, Y);
			const FVector2D Middle = Map.GetCellCenter(Cell);
			const double Along01 = LengthSquared > 0.0 ? FMath::Clamp(FVector2D::DotProduct(Middle - From, Along) / LengthSquared, 0.0, 1.0) : 0.0;
			const double Edge01 = FVector2D::Distance(Middle, From + Along * Along01) / RadiusCm;
			if (Edge01 >= 1.0)
			{
				continue;
			}
			// Eine halb gedrückte Stelle ist so weit wie eine, die vor der halben Zeit ganz unten war.
			const float Step = static_cast<float>(GetClock(NowSec) - Edge01 * Edge01);
			float& Pixel = Map.At(Cell);
			bChanged |= Step > Pixel;
			Pixel = FMath::Max(Pixel, Step);
		}
	}
	if (bChanged)
	{
		Map.AddChange(Cells);
	}
}

void FSLTrackMap::PressBox(const FTransform& Frame, const FBox& Local, double RadiusCm, double NowSec)
{
	if (!Local.IsValid || RadiusCm <= 0.0)
	{
		return;
	}
	// Kreise im Abstand eines Radius überlappen so weit, dass dazwischen keine Lücke bleibt.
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

double FSLTrackMap::GetShare01(const FVector2D& Place, double NowSec) const
{
	return FMath::Clamp(1.0 - (GetClock(NowSec) - Map.Find(Map.GetCell(Place))), 0.0, 1.0);
}
