#include "SLRoofMap.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

namespace
{
	/** Höher als jedes Dach über der Straße. Auf einem Hochhaus steht die Kamera selbst oben. */
	constexpr double RoofSearchUpCm = 40000.0;
	constexpr double RoofSearchDownCm = 10000.0;

	/** Weiter weg wirft höchstens noch ein Berg Schatten. */
	constexpr double SunTraceCm = 30000.0;

	/** Der Strahl zur Sonne beginnt etwas über dem Boden, sonst träfe er ihn selbst. */
	constexpr double SunLiftCm = 20.0;

	/** Nur, was fest steht. Autos und Personen halten den Regen nicht auf. */
	FCollisionResponseParams MakeRoofResponses()
	{
		FCollisionResponseParams Responses(ECR_Ignore);
		Responses.CollisionResponse.SetResponse(ECC_WorldStatic, ECR_Block);
		Responses.CollisionResponse.SetResponse(ECC_WorldDynamic, ECR_Block);
		return Responses;
	}
}

FSLRoofMap::FSLRoofMap()
	: Map(PixelCount, SizeCm, FLinearColor(OpenSky, 1.0f, 1.0f, 1.0f))
{
	AddOpen(Map.GetWindow());
}

void FSLRoofMap::MoveTo(const FVector& ViewLocation)
{
	ViewZ = ViewLocation.Z;
	const TArray<FIntRect> Fresh = Map.MoveTo(FVector2D(ViewLocation));
	if (Fresh.IsEmpty())
	{
		return;
	}
	const FIntRect Window = Map.GetWindow();
	Open.RemoveAll([&Window](const FIntPoint& Cell) { return !Window.Contains(Cell); });
	for (const FIntRect& Cells : Fresh)
	{
		AddOpen(Cells);
	}
}

void FSLRoofMap::Refresh()
{
	Open.Reset();
	AddOpen(Map.GetWindow());
}

void FSLRoofMap::AddOpen(const FIntRect& Cells)
{
	Open.Reserve(Open.Num() + Cells.Area());
	for (int32 Y = Cells.Min.Y; Y < Cells.Max.Y; ++Y)
	{
		for (int32 X = Cells.Min.X; X < Cells.Max.X; ++X)
		{
			Open.Add(FIntPoint(X, Y));
		}
	}
}

int32 FSLRoofMap::Trace(const UWorld& World, int32 MaxCount)
{
	static const FCollisionResponseParams RoofResponses = MakeRoofResponses();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLRoof), /*bTraceComplex*/ false);
	const int32 Count = FMath::Min(MaxCount, Open.Num());
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FIntPoint Cell = Open.Pop(EAllowShrinking::No);
		const FVector2D Place = Map.GetCellCenter(Cell);
		FHitResult Hit;
		const bool bHit = World.LineTraceSingleByChannel(Hit, FVector(Place, ViewZ + RoofSearchUpCm), FVector(Place, ViewZ - RoofSearchDownCm), ECC_Visibility, Params, RoofResponses);
		const float TopCm = bHit ? static_cast<float>(Hit.ImpactPoint.Z) : OpenSky;
		if (Map.At(Cell).R != TopCm)
		{
			Map.At(Cell).R = TopCm;
			Map.AddChange(FIntRect(Cell, Cell + FIntPoint(1, 1)));
		}
		const bool bLeadsBlock = (Cell.X & 1) == 0 && (Cell.Y & 1) == 0;
		if (bHit && bLeadsBlock)
		{
			TraceSun(World, Cell, Hit.ImpactPoint);
		}
	}
	return Count;
}

void FSLRoofMap::TraceSun(const UWorld& World, const FIntPoint& Cell, const FVector& Top)
{
	static const FCollisionResponseParams SunResponses = MakeRoofResponses();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLSunMap), /*bTraceComplex*/ false);
	const FVector Start = Top + FVector(0.0, 0.0, SunLiftCm);
	float Light[FSLSunExposure::PartCount];
	for (int32 Part = 0; Part < FSLSunExposure::PartCount; ++Part)
	{
		const FVector End = Start + FSLSunExposure::GetSunDirection(Part) * SunTraceCm;
		Light[Part] = World.LineTraceTestByChannel(Start, End, ECC_Visibility, Params, SunResponses) ? 0.0f : 1.0f;
	}
	const FIntRect Window = Map.GetWindow();
	for (int32 Index = 0; Index < 4; ++Index)
	{
		const FIntPoint Near = Cell + FIntPoint(Index & 1, Index >> 1);
		if (Window.Contains(Near))
		{
			FLinearColor& Pixel = Map.At(Near);
			Pixel = FLinearColor(Pixel.R, Light[0], Light[1], Light[2]);
			Map.AddChange(FIntRect(Near, Near + FIntPoint(1, 1)));
		}
	}
}

bool FSLRoofMap::IsInside(const FVector2D& Place) const
{
	return (Place - Map.GetCenter()).GetAbs().GetMax() <= SizeCm * 0.48;
}

double FSLRoofMap::Blend(const FVector2D& Place, TFunctionRef<double(const FLinearColor&)> GetValue) const
{
	const FVector2D Scaled = Place / Map.GetCellCm() - FVector2D(0.5, 0.5);
	const FIntPoint Low(FMath::FloorToInt32(Scaled.X), FMath::FloorToInt32(Scaled.Y));
	const FVector2D Share(Scaled.X - Low.X, Scaled.Y - Low.Y);
	const auto Read = [this, &Low, &GetValue](int32 X, int32 Y) { return GetValue(Map.At(Low + FIntPoint(X, Y))); };
	return FMath::BiLerp(Read(0, 0), Read(1, 0), Read(0, 1), Read(1, 1), Share.X, Share.Y);
}

FSLSunExposure FSLRoofMap::GetExposure(const FVector& Place, const FVector& Normal) const
{
	const FSLSunExposure Facing = FSLSunExposure::FromNormal(Normal);
	const FVector2D Flat(Place);
	if (!IsInside(Flat))
	{
		return Facing;
	}
	const FSLSunExposure Light = {
		Blend(Flat, [](const FLinearColor& Pixel) { return static_cast<double>(Pixel.G); }),
		Blend(Flat, [](const FLinearColor& Pixel) { return static_cast<double>(Pixel.B); }),
		Blend(Flat, [](const FLinearColor& Pixel) { return static_cast<double>(Pixel.A); })
	};
	return Facing * Light;
}

double FSLRoofMap::GetShelter01(const FVector& Place, const FVector& Normal) const
{
	const FVector Probe = Place + Normal * ProbeCm;
	if (!IsInside(FVector2D(Probe)))
	{
		return 0.0;
	}
	return Blend(FVector2D(Probe), [&Probe](const FLinearColor& Pixel) { return Pixel.R > Probe.Z + SlackCm ? 1.0 : 0.0; });
}

bool FSLRoofMap::IsRainBlocked(const FVector& Drop, const FVector& Flight) const
{
	const auto GetTop = [this](const FVector& Place)
	{
		const FVector2D Flat(Place);
		return IsInside(Flat) ? static_cast<double>(Map.At(Map.GetCell(Flat)).R) : static_cast<double>(OpenSky);
	};
	constexpr double RoofSkinCm = 5.0;
	const double Top = GetTop(Drop);
	if (Top <= Drop.Z + RoofSkinCm)
	{
		return false;
	}
	// Den Weg zurück bis auf Dachhöhe: Lag irgendwo etwas darüber, kam der Tropfen dort nicht vorbei.
	constexpr double LeastFall = 0.1;
	const FVector Back = -Flight / FMath::Max(-Flight.Z, LeastFall * Flight.Size());
	constexpr int32 StepCount = 4;
	for (int32 Step = 1; Step <= StepCount; ++Step)
	{
		const FVector Earlier = Drop + Back * ((Top - Drop.Z) * Step / StepCount);
		if (GetTop(Earlier) > Earlier.Z - SlackCm)
		{
			return true;
		}
	}
	return false;
}
