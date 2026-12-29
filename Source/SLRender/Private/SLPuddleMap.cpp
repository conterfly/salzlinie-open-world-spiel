#include "SLPuddleMap.h"

#include "SLLog.h"
#include "SLPuddleMask.h"

FSLPuddleMap::FSLPuddleMap()
	: Map(PixelCount, PixelCount * USLPuddleMask::CellCm, 0)
{
}

void FSLPuddleMap::MoveTo(const FVector2D& ViewLocation)
{
	for (const FIntRect& Cells : Map.MoveTo(ViewLocation))
	{
		Copy(Cells);
	}
}

void FSLPuddleMap::Add(const USLPuddleMask& Mask)
{
	Tiles.Add(Mask.GetTile(), &Mask);
	const FIntPoint Low = Mask.GetTile() * USLPuddleMask::CellCount;
	FIntRect Cells(Low, Low + FIntPoint(USLPuddleMask::CellCount, USLPuddleMask::CellCount));
	Cells.Clip(Map.GetWindow());
	if (Cells.Width() > 0 && Cells.Height() > 0)
	{
		Copy(Cells);
	}
}

void FSLPuddleMap::Remove(const USLPuddleMask& Mask)
{
	// Was schon in der Karte steht, darf bleiben: Entladen wird erst weit weg von der Kamera.
	const TWeakObjectPtr<const USLPuddleMask>* const Known = Tiles.Find(Mask.GetTile());
	if (Known != nullptr && (!Known->IsValid() || Known->Get() == &Mask))
	{
		Tiles.Remove(Mask.GetTile());
	}
}

void FSLPuddleMap::Copy(const FIntRect& Cells)
{
	const FIntPoint First = USLPuddleMask::GetTile(Cells.Min);
	const FIntPoint Last = USLPuddleMask::GetTile(Cells.Max - FIntPoint(1, 1));
	TArray<uint8> Row;
	for (int32 TileY = First.Y; TileY <= Last.Y; ++TileY)
	{
		for (int32 TileX = First.X; TileX <= Last.X; ++TileX)
		{
			const TWeakObjectPtr<const USLPuddleMask>* const Known = Tiles.Find(FIntPoint(TileX, TileY));
			const USLPuddleMask* const Mask = Known != nullptr ? Known->Get() : nullptr;
			if (Mask == nullptr || Mask->IsEmpty())
			{
				continue;
			}
			const FIntPoint Low = FIntPoint(TileX, TileY) * USLPuddleMask::CellCount;
			FIntRect Part(Low, Low + FIntPoint(USLPuddleMask::CellCount, USLPuddleMask::CellCount));
			Part.Clip(Cells);
			Row.SetNumUninitialized(Part.Width());
			for (int32 Y = Part.Min.Y; Y < Part.Max.Y; ++Y)
			{
				if (!Mask->ReadRow(Y - Low.Y, Part.Min.X - Low.X, Row))
				{
					UE_LOG(LogSLRender, Warning, TEXT("Senkenkarte %d/%d ist beschaedigt. Mit sl.Puddle.Build neu bauen"), TileX, TileY);
					break;
				}
				for (int32 X = Part.Min.X; X < Part.Max.X; ++X)
				{
					Map.At(FIntPoint(X, Y)) = Row[X - Part.Min.X];
				}
			}
			Map.AddChange(Part);
		}
	}
}

double FSLPuddleMap::GetHollowCm(const FVector2D& Place) const
{
	const FVector2D FromCenter = (Place - Map.GetCenter()).GetAbs();
	if (FromCenter.GetMax() > Map.GetSizeCm() * 0.49)
	{
		return 0.0;
	}
	const FVector2D Scaled = Place / Map.GetCellCm() - FVector2D(0.5, 0.5);
	const FIntPoint Low(FMath::FloorToInt32(Scaled.X), FMath::FloorToInt32(Scaled.Y));
	const auto Read = [this, &Low](int32 X, int32 Y) { return Map.At(Low + FIntPoint(X, Y)) * USLPuddleMask::DepthStepCm; };
	return FMath::BiLerp(Read(0, 0), Read(1, 0), Read(0, 1), Read(1, 1), Scaled.X - Low.X, Scaled.Y - Low.Y);
}
