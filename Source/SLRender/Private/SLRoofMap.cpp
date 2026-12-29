#include "SLRoofMap.h"

#include "CollisionQueryParams.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"

namespace
{
	/** Höher als jedes Dach über der Straße. Auf einem Hochhaus steht die Kamera selbst oben. */
	constexpr double RoofSearchUpCm = 40000.0;
	constexpr double RoofSearchDownCm = 10000.0;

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
	: Map(PixelCount, SizeCm, OpenSky)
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
		if (Map.At(Cell) != TopCm)
		{
			Map.At(Cell) = TopCm;
			Map.AddChange(FIntRect(Cell, Cell + FIntPoint(1, 1)));
		}
	}
	return Count;
}

double FSLRoofMap::GetShelter01(const FVector& Place, const FVector& Normal) const
{
	const FVector Probe = Place + Normal * ProbeCm;
	const FVector2D FromCenter = (FVector2D(Probe) - Map.GetCenter()).GetAbs();
	if (FromCenter.GetMax() > SizeCm * 0.48)
	{
		return 0.0;
	}
	const FVector2D Scaled = FVector2D(Probe) / Map.GetCellCm() - FVector2D(0.5, 0.5);
	const FIntPoint Low(FMath::FloorToInt32(Scaled.X), FMath::FloorToInt32(Scaled.Y));
	const FVector2D Share(Scaled.X - Low.X, Scaled.Y - Low.Y);
	const auto IsCovered = [this, &Probe, &Low](int32 X, int32 Y) { return Map.At(Low + FIntPoint(X, Y)) > Probe.Z + SlackCm ? 1.0 : 0.0; };
	return FMath::BiLerp(IsCovered(0, 0), IsCovered(1, 0), IsCovered(0, 1), IsCovered(1, 1), Share.X, Share.Y);
}
