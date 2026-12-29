#include "SLPuddleFinder.h"

#include "SLRoadPath.h"
#include "SLRoadSettings.h"
#include "SLRoadTypes.h"
#include "SLSurfaceTypes.h"

namespace
{
	struct FGroundRelief
	{
		const TCHAR* Surface;
		double ReliefCm;
	};

	/** Fehlende Bodenarten lassen das Wasser versickern: Gras und Sand. */
	constexpr FGroundRelief GroundReliefs[] =
	{
		{ TEXT("Asphalt"), 1.0 }, { TEXT("Concrete"), 0.7 }, { TEXT("Cobble"), 1.2 }, { TEXT("Gravel"), 1.6 }, { TEXT("Dirt"), 2.5 }, { TEXT("Mud"), 3.0 }
	};

	/** Größe der Unebenheiten: lange Mulden und kleine Dellen darin. */
	constexpr double WideBumpCm = 420.0;
	constexpr double SmallBumpCm = 130.0;
	constexpr double SmallBumpShare = 0.35;

	/** Quergefälle: Von der Mitte zum Rand fällt die Straße um 1,5 %, damit Wasser abläuft. */
	constexpr double CrossSlope01 = 0.015;

	/** Rille eines Reifens: Abstand von der Spurmitte, halbe Breite und Tiefe. */
	constexpr double RutOffsetCm = 78.0;
	constexpr double RutHalfWidthCm = 30.0;
	constexpr double RutDepthCm = 0.9;

	/** So weit reicht das Gefälle eines Stücks höchstens neben die Fahrbahn. Dahinter gilt der Boden, wie er ist. */
	double GetRoadDropCm(const FSLPuddleRoad& Road, double SideCm)
	{
		double DropCm = FMath::Abs(SideCm) * CrossSlope01;
		for (const double LaneCm : Road.LaneOffsetsCm)
		{
			const double FromRutCm = FMath::Abs(FMath::Abs(SideCm - LaneCm) - RutOffsetCm);
			DropCm += RutDepthCm * FMath::Exp(-FMath::Square(FromRutCm / RutHalfWidthCm));
		}
		return DropCm;
	}

	/** Eine Zelle, die das Wasser in dieser Höhe erreicht. */
	struct FFloodCell
	{
		float LevelCm;
		int32 Index;

		/** Niedrigste zuerst. Bei gleicher Höhe entscheidet die Stelle, damit das Ergebnis immer gleich ist. */
		bool operator<(const FFloodCell& Other) const { return LevelCm != Other.LevelCm ? LevelCm < Other.LevelCm : Index < Other.Index; }
	};
}

double FSLPuddleFinder::GetReliefCm(uint8 Surface)
{
	const TArray<FSLSurfaceType>& Types = FSLSurfaceTypes::GetAll();
	if (!Types.IsValidIndex(Surface))
	{
		return 0.0;
	}
	for (const FGroundRelief& Relief : GroundReliefs)
	{
		if (FCString::Strcmp(Relief.Surface, Types[Surface].Name) == 0)
		{
			return Relief.ReliefCm;
		}
	}
	return 0.0;
}

TArray<FSLPuddleRoad> FSLPuddleFinder::MakeRoads(TConstArrayView<FSLRoadRecord> Roads, const USLRoadSettings& Settings)
{
	const FSLRoadRules Rules = Settings.MakeRules();
	TArray<FSLPuddleRoad> Parts;
	for (const FSLRoadRecord& Road : Roads)
	{
		FSLPuddleRoad Part;
		Part.HalfWidthCm = Road.Profile.GetHalfWidthCm();
		for (int32 Lane = 0; Lane < Road.Profile.GetTotalLaneCount(); ++Lane)
		{
			Part.LaneOffsetsCm.Add(Road.Profile.GetLaneOffsetCm(Lane));
		}
		const FSLRoadPath Path = FSLRoadPath::Make(Road.Knots, Rules);
		for (int32 Row = 1; Row < Path.Rows.Num(); ++Row)
		{
			Part.Start = FVector2D(Path.Rows[Row - 1].Position);
			Part.End = FVector2D(Path.Rows[Row].Position);
			Parts.Add(Part);
		}
	}
	return Parts;
}

void FSLPuddleFinder::AddRelief(FSLPuddleGround& Ground, TConstArrayView<FSLPuddleRoad> Roads)
{
	// Erst nur merken: Wo sich zwei Stücke überlappen, soll das Gefälle nicht doppelt zählen.
	TArray<float> Drops;
	Drops.Init(0.0f, Ground.HeightsCm.Num());
	for (const FSLPuddleRoad& Road : Roads)
	{
		const FVector2D Way = Road.End - Road.Start;
		const double LengthCm = Way.Size();
		if (LengthCm < UE_DOUBLE_KINDA_SMALL_NUMBER)
		{
			continue;
		}
		const FVector2D Along = Way / LengthCm;
		const FVector2D Side(-Along.Y, Along.X);
		const auto GetFirst = [&Ground, &Road](double Low, double Origin) { return FMath::FloorToInt32((Low - Road.HalfWidthCm - Origin) / Ground.SpacingCm); };
		const auto GetLast = [&Ground, &Road](double High, double Origin) { return FMath::CeilToInt32((High + Road.HalfWidthCm - Origin) / Ground.SpacingCm); };
		const int32 FirstColumn = FMath::Max(GetFirst(FMath::Min(Road.Start.X, Road.End.X), Ground.FirstPoint.X), 0);
		const int32 LastColumn = FMath::Min(GetLast(FMath::Max(Road.Start.X, Road.End.X), Ground.FirstPoint.X), Ground.ColumnCount - 1);
		const int32 FirstRow = FMath::Max(GetFirst(FMath::Min(Road.Start.Y, Road.End.Y), Ground.FirstPoint.Y), 0);
		const int32 LastRow = FMath::Min(GetLast(FMath::Max(Road.Start.Y, Road.End.Y), Ground.FirstPoint.Y), Ground.RowCount - 1);
		for (int32 Row = FirstRow; Row <= LastRow; ++Row)
		{
			for (int32 Column = FirstColumn; Column <= LastColumn; ++Column)
			{
				const FVector2D FromStart = Ground.FirstPoint + FVector2D(Column, Row) * Ground.SpacingCm - Road.Start;
				const double AlongCm = FVector2D::DotProduct(FromStart, Along);
				const double SideCm = FVector2D::DotProduct(FromStart, Side);
				// Ein halbes Feld Überstand schließt die Keile zwischen zwei Stücken in einer Kurve.
				if (AlongCm < -Ground.SpacingCm || AlongCm > LengthCm + Ground.SpacingCm || FMath::Abs(SideCm) > Road.HalfWidthCm)
				{
					continue;
				}
				float& Drop = Drops[Row * Ground.ColumnCount + Column];
				Drop = FMath::Max(Drop, static_cast<float>(GetRoadDropCm(Road, SideCm)));
			}
		}
	}

	for (int32 Index = 0; Index < Ground.HeightsCm.Num(); ++Index)
	{
		const double ReliefCm = GetReliefCm(Ground.Surfaces[Index]);
		if (ReliefCm > 0.0)
		{
			const FVector2D Place = Ground.FirstPoint + FVector2D(Index % Ground.ColumnCount, Index / Ground.ColumnCount) * Ground.SpacingCm;
			const double Bump = FMath::PerlinNoise2D(Place / WideBumpCm) + SmallBumpShare * FMath::PerlinNoise2D(Place / SmallBumpCm);
			Ground.HeightsCm[Index] += static_cast<float>(ReliefCm * Bump) - Drops[Index];
		}
	}
}

TArray<float> FSLPuddleFinder::FindHollows(const FSLPuddleGround& Ground)
{
	const int32 CellCount = Ground.HeightsCm.Num();
	TArray<float> Levels;
	Levels.Init(MAX_flt, CellCount);
	TArray<FFloodCell> Open;
	const auto Reach = [&Levels, &Open](int32 Index, float LevelCm)
	{
		if (LevelCm < Levels[Index])
		{
			Levels[Index] = LevelCm;
			Open.HeapPush({ LevelCm, Index });
		}
	};
	for (int32 Index = 0; Index < CellCount; ++Index)
	{
		const int32 Column = Index % Ground.ColumnCount;
		const int32 Row = Index / Ground.ColumnCount;
		const bool bIsBorder = Column == 0 || Row == 0 || Column == Ground.ColumnCount - 1 || Row == Ground.RowCount - 1;
		const bool bDrains = Ground.Surfaces[Index] != FSLPuddleGround::NoSurface && GetReliefCm(Ground.Surfaces[Index]) <= 0.0;
		if (bIsBorder || bDrains)
		{
			Reach(Index, Ground.HeightsCm[Index]);
		}
	}

	// Vom niedrigsten Rand aus nach innen: So bekommt jede Zelle den Wasserstand, bei dem ihre Senke überläuft.
	while (!Open.IsEmpty())
	{
		FFloodCell Cell;
		Open.HeapPop(Cell, EAllowShrinking::No);
		if (Cell.LevelCm > Levels[Cell.Index])
		{
			continue;
		}
		const int32 Column = Cell.Index % Ground.ColumnCount;
		const int32 Row = Cell.Index / Ground.ColumnCount;
		for (int32 StepY = -1; StepY <= 1; ++StepY)
		{
			for (int32 StepX = -1; StepX <= 1; ++StepX)
			{
				const int32 NextColumn = Column + StepX;
				const int32 NextRow = Row + StepY;
				if (NextColumn < 0 || NextRow < 0 || NextColumn >= Ground.ColumnCount || NextRow >= Ground.RowCount)
				{
					continue;
				}
				const int32 Next = NextRow * Ground.ColumnCount + NextColumn;
				Reach(Next, FMath::Max(Cell.LevelCm, Ground.HeightsCm[Next]));
			}
		}
	}

	TArray<float> Hollows;
	Hollows.SetNumZeroed(CellCount);
	for (int32 Index = 0; Index < CellCount; ++Index)
	{
		const double DepthCm = Levels[Index] - Ground.HeightsCm[Index];
		if (DepthCm > MinHollowCm && GetReliefCm(Ground.Surfaces[Index]) > 0.0)
		{
			Hollows[Index] = static_cast<float>(FMath::Min(DepthCm - MinHollowCm, MaxHollowCm));
		}
	}
	return Hollows;
}
