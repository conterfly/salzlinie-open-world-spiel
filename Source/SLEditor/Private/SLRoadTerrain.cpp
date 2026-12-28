#include "SLRoadTerrain.h"

#include "EngineUtils.h"
#include "Landscape.h"
#include "LandscapeEdit.h"
#include "LandscapeEditLayer.h"
#include "LandscapeInfo.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "ScopedTransaction.h"
#include "SLJunctionShape.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadPath.h"
#include "SLRoadSettings.h"
#include "SLSurfaceTypes.h"
#include "SLTerrainMaps.h"

namespace
{
	/** Weniger zählt nicht als Änderung. */
	constexpr double SameHeightCm = 0.5;

	/** Werte je Zentimeter Höhe in der 16-Bit-Karte, bei Scale Z = 1. */
	constexpr double StepsPerUnit = 128.0;
	constexpr int32 MiddleValue = 32768;

	/** Gerades Stück, unter dem das Gelände auf Höhe der Straße liegt. */
	struct FStrip
	{
		FVector Start;
		FVector End;

		/** In Richtung des Stücks gesehen. */
		double LeftCm = 0.0;
		double RightCm = 0.0;

		uint8 Surface = 0;
	};

	/** Neben Asphalt und Pflaster liegt Schotter, ein Feldweg besteht aus Erde. */
	uint8 FindSurface(FName RoadSurface, const USLRoadSettings& Settings)
	{
		const TArray<FSLSurfaceType>& Types = FSLSurfaceTypes::GetAll();
		const UPhysicalMaterial* const Material = Settings.FindPhysicalMaterial(RoadSurface);
		const int32 Found = Material != nullptr ? FSLSurfaceTypes::FindIndex(Material->SurfaceType) : INDEX_NONE;
		if (Found != INDEX_NONE && FCString::Strcmp(Types[Found].Name, TEXT("Dirt")) == 0)
		{
			return static_cast<uint8>(Found);
		}
		const int32 Gravel = Types.IndexOfByPredicate([](const FSLSurfaceType& Entry) { return FCString::Strcmp(Entry.Name, TEXT("Gravel")) == 0; });
		return static_cast<uint8>(FMath::Max(Gravel, 0));
	}

	TArray<FStrip> MakeStrips(TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const USLRoadSettings& Settings)
	{
		const FSLRoadRules Rules = Settings.MakeRules();
		const double VergeCm = Settings.VergeWidthM * 100.0;
		TArray<FStrip> Strips;
		for (const FSLRoadRecord& Road : Roads)
		{
			const FSLRoadPath Path = FSLRoadPath::Make(Road.Knots, Rules);
			const double HalfCm = Road.Profile.GetHalfWidthCm() + VergeCm;
			const uint8 Surface = FindSurface(Road.Profile.Surface, Settings);
			for (int32 Row = 1; Row < Path.Rows.Num(); ++Row)
			{
				Strips.Add({ Path.Rows[Row - 1].Position, Path.Rows[Row].Position, HalfCm + USLRoadMeshBuilder::GetEdgeWidthCm(Road.LeftEdge),
					HalfCm + USLRoadMeshBuilder::GetEdgeWidthCm(Road.RightEdge), Surface });
			}
		}
		for (const FSLJunctionRecord& Junction : Junctions)
		{
			FSLJunctionShape Shape;
			FString Problem;
			if (!Shape.Make(Junction, Rules, Problem))
			{
				continue;
			}
			for (int32 Arm = 0; Arm < Shape.Arms.Num(); ++Arm)
			{
				// Die Ecken neben einem Arm gehören dazu, mit Bordstein und Gehweg.
				const FSLRoadProfile& Profile = Junction.Arms[Arm].Profile;
				const double HalfCm = Profile.GetHalfWidthCm() + Rules.CornerRadiusCm + USLRoadMeshBuilder::GetEdgeWidthCm(ESLRoadEdge::Sidewalk) + VergeCm;
				Strips.Add({ Shape.Center, Shape.GetSocket(Arm), HalfCm, HalfCm, FindSurface(Profile.Surface, Settings) });
			}
		}
		return Strips;
	}

	/** Erlaubte Höhen je Punkt. Straßen, die sich überschneiden, begrenzen beide. */
	class FLimits
	{
	public:
		FLimits(const FSLHeightGrid& InGrid, const USLRoadSettings& Settings)
			: Grid(InGrid)
			, GapCm(Settings.GroundGapCm)
			, Slope01(FMath::Max(Settings.BankSlopePct / 100.0, UE_DOUBLE_KINDA_SMALL_NUMBER))
		{
			Lowest.Init(-MAX_dbl, Grid.HeightsCm.Num());
			Highest.Init(MAX_dbl, Grid.HeightsCm.Num());
			Paint.Init(NoPaint, Grid.HeightsCm.Num());
			MinCm = FMath::Min(Grid.HeightsCm);
			MaxCm = FMath::Max(Grid.HeightsCm);
		}

		void Add(const FStrip& Strip)
		{
			// Weiter als bis hierhin kann die Böschung nicht reichen.
			const double RiseCm = FMath::Max3(MaxCm - FMath::Min(Strip.Start.Z, Strip.End.Z), FMath::Max(Strip.Start.Z, Strip.End.Z) - MinCm, 0.0) + GapCm;
			const double ReachCm = FMath::Max(Strip.LeftCm, Strip.RightCm) + RiseCm / Slope01;
			const int32 FirstColumn = FMath::Max(FMath::FloorToInt32((FMath::Min(Strip.Start.X, Strip.End.X) - ReachCm - Grid.FirstPoint.X) / Grid.SpacingCm), 0);
			const int32 LastColumn = FMath::Min(FMath::CeilToInt32((FMath::Max(Strip.Start.X, Strip.End.X) + ReachCm - Grid.FirstPoint.X) / Grid.SpacingCm), Grid.ColumnCount - 1);
			const int32 FirstRow = FMath::Max(FMath::FloorToInt32((FMath::Min(Strip.Start.Y, Strip.End.Y) - ReachCm - Grid.FirstPoint.Y) / Grid.SpacingCm), 0);
			const int32 LastRow = FMath::Min(FMath::CeilToInt32((FMath::Max(Strip.Start.Y, Strip.End.Y) + ReachCm - Grid.FirstPoint.Y) / Grid.SpacingCm), Grid.RowCount - 1);

			const FVector2D Start(Strip.Start);
			const FVector2D Way = FVector2D(Strip.End) - Start;
			const double WaySquared = FMath::Max(Way.SizeSquared(), UE_DOUBLE_SMALL_NUMBER);
			for (int32 Row = FirstRow; Row <= LastRow; ++Row)
			{
				for (int32 Column = FirstColumn; Column <= LastColumn; ++Column)
				{
					const FVector2D ToPoint = Grid.FirstPoint + FVector2D(Column, Row) * Grid.SpacingCm - Start;
					const double Share01 = FMath::Clamp(FVector2D::DotProduct(ToPoint, Way) / WaySquared, 0.0, 1.0);
					const bool bIsRight = Way.X * ToPoint.Y - Way.Y * ToPoint.X > 0.0;
					const double OutsideCm = FMath::Max((ToPoint - Way * Share01).Size() - (bIsRight ? Strip.RightCm : Strip.LeftCm), 0.0);
					const double BaseCm = FMath::Lerp(Strip.Start.Z, Strip.End.Z, Share01) - GapCm;
					const int32 Index = Row * Grid.ColumnCount + Column;
					Lowest[Index] = FMath::Max(Lowest[Index], BaseCm - OutsideCm * Slope01);
					Highest[Index] = FMath::Min(Highest[Index], BaseCm + OutsideCm * Slope01);
					if (OutsideCm <= 0.0 && Paint[Index] == NoPaint)
					{
						Paint[Index] = Strip.Surface;
					}
				}
			}
		}

		/** Wo sich zwei Straßen widersprechen, gewinnt die tiefere, damit nirgends Erde auf der Fahrbahn liegt. */
		double GetHeightCm(int32 Index) const { return FMath::Min(FMath::Max(Grid.HeightsCm[Index], Lowest[Index]), Highest[Index]); }

		/** NoPaint, wo keine Straße liegt. */
		int32 GetPaint(int32 Index) const { return Paint[Index]; }

		static constexpr int32 NoPaint = INDEX_NONE;

	private:
		const FSLHeightGrid& Grid;
		double GapCm;
		double Slope01;
		double MinCm = 0.0;
		double MaxCm = 0.0;
		TArray<double> Lowest;
		TArray<double> Highest;
		TArray<int32> Paint;
	};

	ALandscape* FindLandscape(UWorld& World)
	{
		const TActorIterator<ALandscape> It(&World);
		return It ? *It : nullptr;
	}
}

int32 FSLRoadTerrain::Fit(FSLHeightGrid& Grid, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const USLRoadSettings& Settings)
{
	if (!ensureMsgf(!Grid.HeightsCm.IsEmpty() && Grid.HeightsCm.Num() == Grid.ColumnCount * Grid.RowCount, TEXT("Raster und Hoehen passen nicht zusammen")))
	{
		return 0;
	}
	FLimits Limits(Grid, Settings);
	for (const FStrip& Strip : MakeStrips(Roads, Junctions, Settings))
	{
		Limits.Add(Strip);
	}
	int32 ChangedCount = 0;
	for (int32 Index = 0; Index < Grid.HeightsCm.Num(); ++Index)
	{
		const double NewCm = Limits.GetHeightCm(Index);
		ChangedCount += FMath::Abs(NewCm - Grid.HeightsCm[Index]) > SameHeightCm ? 1 : 0;
		Grid.HeightsCm[Index] = NewCm;
		if (!Grid.Surfaces.IsEmpty() && Limits.GetPaint(Index) != FLimits::NoPaint)
		{
			Grid.Surfaces[Index] = static_cast<uint8>(Limits.GetPaint(Index));
		}
	}
	return ChangedCount;
}

int32 FSLRoadTerrain::FitMaps(FSLTerrainMaps& Maps, const FSLTerrainSpec& Spec, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions,
	const USLRoadSettings& Settings)
{
	FSLHeightGrid Grid;
	Grid.ColumnCount = Spec.GetVertexCount();
	Grid.RowCount = Grid.ColumnCount;
	Grid.SpacingCm = Spec.SpacingCm;
	Grid.FirstPoint = FVector2D(-(Grid.ColumnCount - 1) / 2.0 * Spec.SpacingCm);
	Grid.Surfaces = MoveTemp(Maps.Surfaces);
	Grid.HeightsCm.Reserve(Maps.Heights.Num());
	for (const uint16 Value : Maps.Heights)
	{
		Grid.HeightsCm.Add(Spec.GetHeightCm(Value));
	}
	const int32 ChangedCount = Fit(Grid, Roads, Junctions, Settings);
	for (int32 Index = 0; Index < Maps.Heights.Num(); ++Index)
	{
		const int32 Value = MiddleValue + FMath::RoundToInt32(Grid.HeightsCm[Index] * StepsPerUnit / Spec.HeightScale);
		Maps.Heights[Index] = static_cast<uint16>(FMath::Clamp(Value, 0, static_cast<int32>(MAX_uint16)));
	}
	Maps.Surfaces = MoveTemp(Grid.Surfaces);
	return ChangedCount;
}

bool FSLRoadTerrain::FitLandscape(UWorld& World, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const USLRoadSettings& Settings,
	int32& OutChangedCount, FString& OutProblem)
{
	OutChangedCount = 0;
	ALandscape* const Landscape = FindLandscape(World);
	ULandscapeInfo* const Info = Landscape != nullptr ? Landscape->GetLandscapeInfo() : nullptr;
	FIntRect Extent;
	if (Info == nullptr || !Info->GetLandscapeExtent(Extent))
	{
		OutProblem = TEXT("Die Karte hat kein geladenes Gelaende");
		return false;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "FitTerrain", "Gel\u00E4nde an Stra\u00DFen anpassen"));
	Landscape->Modify();

	// [PRÜFEN: Zugriff in 5.9] Mit Edit Layers schreibt der Editor in die unterste Ebene, ohne sie direkt ins Gelände.
	FHeightmapAccessor</*bInUseInterp*/ false> Accessor(Info);
	if (const ULandscapeEditLayerBase* const Layer = Landscape->HasLayersContent() ? Landscape->GetEditLayerConst(0) : nullptr)
	{
		Accessor.SetEditLayer(Layer->GetGuid());
	}

	FSLHeightGrid Grid;
	Grid.ColumnCount = Extent.Max.X - Extent.Min.X + 1;
	Grid.RowCount = Extent.Max.Y - Extent.Min.Y + 1;
	TArray<uint16> Values;
	// Nicht geladene Stücke liefern nichts, dort bleibt es bei der mittleren Höhe und wird auch nicht geschrieben.
	Values.Init(static_cast<uint16>(MiddleValue), Grid.ColumnCount * Grid.RowCount);
	Accessor.GetDataFast(Extent.Min.X, Extent.Min.Y, Extent.Max.X, Extent.Max.Y, Values.GetData());

	const FTransform Place = Landscape->LandscapeActorToWorld();
	const FVector First = Place.TransformPosition(FVector(Extent.Min.X, Extent.Min.Y, 0.0));
	const double HeightScale = Place.GetScale3D().Z;
	Grid.FirstPoint = FVector2D(First);
	Grid.SpacingCm = Place.GetScale3D().X;
	for (const uint16 Value : Values)
	{
		Grid.HeightsCm.Add(First.Z + (static_cast<double>(Value) - MiddleValue) / StepsPerUnit * HeightScale);
	}
	const TArray<double> Before = Grid.HeightsCm;
	OutChangedCount = Fit(Grid, Roads, Junctions, Settings);

	// Nur Stücke schreiben, in denen sich etwas ändert.
	const int32 QuadCount = Info->ComponentSizeQuads;
	TArray<uint16> Tile;
	for (const auto& Entry : Info->XYtoComponentMap)
	{
		const FIntPoint TileMin = Entry.Key * QuadCount;
		bool bChanged = false;
		Tile.Reset();
		for (int32 Y = TileMin.Y; Y <= TileMin.Y + QuadCount; ++Y)
		{
			for (int32 X = TileMin.X; X <= TileMin.X + QuadCount; ++X)
			{
				const int32 Index = (Y - Extent.Min.Y) * Grid.ColumnCount + X - Extent.Min.X;
				const int32 Value = MiddleValue + FMath::RoundToInt32((Grid.HeightsCm[Index] - First.Z) / HeightScale * StepsPerUnit);
				Tile.Add(static_cast<uint16>(FMath::Clamp(Value, 0, static_cast<int32>(MAX_uint16))));
				bChanged |= FMath::Abs(Grid.HeightsCm[Index] - Before[Index]) > SameHeightCm;
			}
		}
		if (bChanged)
		{
			Accessor.SetData(TileMin.X, TileMin.Y, TileMin.X + QuadCount, TileMin.Y + QuadCount, Tile.GetData());
		}
	}
	return true;
}
