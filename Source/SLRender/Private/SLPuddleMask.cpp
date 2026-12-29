#include "SLPuddleMask.h"

FIntPoint USLPuddleMask::GetTile(const FIntPoint& WorldCell)
{
	return FIntPoint(FMath::FloorToInt32(static_cast<double>(WorldCell.X) / CellCount), FMath::FloorToInt32(static_cast<double>(WorldCell.Y) / CellCount));
}

uint8 USLPuddleMask::ToByte(double DepthCm)
{
	return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(DepthCm / DepthStepCm), 0, static_cast<int32>(MAX_uint8)));
}

void USLPuddleMask::Pack(const FIntPoint& NewTile, TConstArrayView<uint8> Depths)
{
	if (!ensureMsgf(Depths.Num() == CellCount * CellCount, TEXT("Eine Senkenkarte hat %d Werte, nicht %d"), CellCount * CellCount, Depths.Num()))
	{
		return;
	}
	Tile = NewTile;
	Runs.Reset();
	RowStarts.Reset(CellCount + 1);
	for (int32 Row = 0; Row < CellCount; ++Row)
	{
		RowStarts.Add(Runs.Num());
		for (int32 Column = 0; Column < CellCount;)
		{
			const uint8 Depth = Depths[Row * CellCount + Column];
			int32 Length = 1;
			while (Length < MAX_uint8 && Column + Length < CellCount && Depths[Row * CellCount + Column + Length] == Depth)
			{
				++Length;
			}
			Runs.Add(static_cast<uint8>(Length));
			Runs.Add(Depth);
			Column += Length;
		}
	}
	RowStarts.Add(Runs.Num());
}

bool USLPuddleMask::ReadRow(int32 Row, int32 Column, TArrayView<uint8> Out) const
{
	if (RowStarts.Num() != CellCount + 1 || Row < 0 || Row >= CellCount || Column < 0 || Column + Out.Num() > CellCount)
	{
		return false;
	}
	int32 Written = 0;
	int32 Start = 0;
	for (int32 Index = RowStarts[Row]; Index + 1 < RowStarts[Row + 1] && Written < Out.Num() && Runs.IsValidIndex(Index + 1); Index += 2)
	{
		const int32 End = Start + Runs[Index];
		while (Written < Out.Num() && Column + Written < End)
		{
			Out[Written++] = Runs[Index + 1];
		}
		Start = End;
	}
	return Written == Out.Num();
}
