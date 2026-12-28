// Tests für Modul 011 (Straßennetz) mit Bauteilen des Editors: Straßentypen, Plan von L_Veyara, Gelände und Neubau.
//
// Im Editor: Tools/Test.ps1 -Filter SL.World.011

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/PlatformTime.h"
#include "SLBuildingTypes.h"
#include "SLHeightmapTool.h"
#include "SLJunctionShape.h"
#include "SLLaneBuilder.h"
#include "SLMeasureLog.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadNetwork.h"
#include "SLRoadPlan.h"
#include "SLRoadSettings.h"
#include "SLRoadSpline.h"
#include "SLRoadTerrain.h"
#include "SLRoadTestNet.h"
#include "SLRoadTool.h"
#include "SLTerrainMaps.h"
#include "SLTestEditorWorld.h"
#include "SLTrafficLight.h"

namespace SLRoadMapTests
{
	const TCHAR* const MeasureFolder = TEXT("011_Strassennetz");

	/** Obere Grenze in den Messwerten, wo nur die untere zählt. Eine Gerade hat einen noch größeren Radius. */
	constexpr double NoLimit = 1000000.0;

	/** Höhe einer Straße an einer Stelle, zwischen zwei Reihen gerade. */
	double GetHeightCm(const TArray<FSLRoadPath::FRow>& Rows, double DistanceCm)
	{
		const int32 Next = FMath::Clamp(Rows.IndexOfByPredicate([DistanceCm](const FSLRoadPath::FRow& Row) { return Row.DistanceCm >= DistanceCm; }), 1, Rows.Num() - 1);
		const FSLRoadPath::FRow& From = Rows[Next - 1];
		const FSLRoadPath::FRow& To = Rows[Next];
		return FMath::Lerp(From.Position.Z, To.Position.Z, (DistanceCm - From.DistanceCm) / (To.DistanceCm - From.DistanceCm));
	}

	/** Größter Knick der Fahrbahn, gemessen in der Mitte zwischen Vorder- und Hinterachse. */
	double GetMaxBumpCm(const TArray<FSLRoadPath::FRow>& Rows)
	{
		constexpr double HalfWheelbaseCm = 135.0;
		double MaxCm = 0.0;
		for (const FSLRoadPath::FRow& Row : Rows)
		{
			if (Row.DistanceCm > HalfWheelbaseCm && Row.DistanceCm < Rows.Last().DistanceCm - HalfWheelbaseCm)
			{
				const double AxlesCm = (GetHeightCm(Rows, Row.DistanceCm - HalfWheelbaseCm) + GetHeightCm(Rows, Row.DistanceCm + HalfWheelbaseCm)) / 2.0;
				MaxCm = FMath::Max(MaxCm, FMath::Abs(Row.Position.Z - AxlesCm));
			}
		}
		return MaxCm;
	}

	/** Höhe des Rasters an einer Stelle, zwischen den Punkten gemittelt. */
	double GetGroundCm(const FSLHeightGrid& Grid, const FVector& Place)
	{
		const FVector2D At = (FVector2D(Place) - Grid.FirstPoint) / Grid.SpacingCm;
		const int32 Column = FMath::Clamp(FMath::FloorToInt32(At.X), 0, Grid.ColumnCount - 2);
		const int32 Row = FMath::Clamp(FMath::FloorToInt32(At.Y), 0, Grid.RowCount - 2);
		const int32 Index = Row * Grid.ColumnCount + Column;
		const double Top = FMath::Lerp(Grid.HeightsCm[Index], Grid.HeightsCm[Index + 1], At.X - Column);
		const double Bottom = FMath::Lerp(Grid.HeightsCm[Index + Grid.ColumnCount], Grid.HeightsCm[Index + Grid.ColumnCount + 1], At.X - Column);
		return FMath::Lerp(Top, Bottom, At.Y - Row);
	}

	ASLRoadSpline* FindLongestRoad(UWorld& World)
	{
		ASLRoadSpline* Longest = nullptr;
		for (TActorIterator<ASLRoadSpline> It(&World); It; ++It)
		{
			if (Longest == nullptr || It->GetSpline().GetSplineLength() > Longest->GetSpline().GetSplineLength())
			{
				Longest = *It;
			}
		}
		return Longest;
	}

	/** Weit weg, wenn die Karte kein Netz hat. */
	FVector GetNearestLanePlace(UWorld& World, const FVector& Place)
	{
		const USLRoadGraphSubsystem* const Roads = World.GetSubsystem<USLRoadGraphSubsystem>();
		return Roads != nullptr && Roads->GetGraph().IsValid() ? Roads->GetNearestLane(Place).Position : FVector(MAX_flt);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadTypesTest, "SL.World.011.Types", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadTypesTest::RunTest(const FString& Parameters)
{
	struct FExpected
	{
		const TCHAR* Name;
		double SpeedKmh;
		int32 LaneCount;
		bool bOneWay;
		double MinRadiusM;
		double MaxGradePct;
	};
	const FExpected Table[] = { { TEXT("Highway"), 130.0, 3, false, 400.0, 8.0 }, { TEXT("Main"), 50.0, 2, false, 60.0, 8.0 }, { TEXT("Side"), 30.0, 1, false, 8.0, 8.0 },
		{ TEXT("Alley"), 20.0, 1, true, 8.0, 8.0 }, { TEXT("Dirt"), 60.0, 1, false, 8.0, 12.0 } };
	const USLRoadSettings& Settings = USLRoadGraphSubsystem::LoadSettings();
	for (const FExpected& Expected : Table)
	{
		const FSLRoadProfile Profile = FSLRoadTestNet::LoadProfile(*this, Expected.Name);
		TestEqual(FString(Expected.Name) + TEXT(": Tempolimit in km/h"), Profile.SpeedKmh, Expected.SpeedKmh, 0.01);
		TestEqual(FString(Expected.Name) + TEXT(": Spuren je Richtung"), Profile.LaneCount, Expected.LaneCount);
		TestTrue(FString(Expected.Name) + TEXT(": Einbahnstrasse"), Profile.bOneWay == Expected.bOneWay);
		TestTrue(FString(Expected.Name) + TEXT(": Kurvenradius"), Profile.MinRadiusCm >= Expected.MinRadiusM * 100.0);
		TestTrue(FString(Expected.Name) + TEXT(": Neigung"), Profile.MaxGrade01 <= Expected.MaxGradePct / 100.0 + UE_KINDA_SMALL_NUMBER);
		TestTrue(FString(Expected.Name) + TEXT(": Belag hat ein Material"), Settings.FindMaterial(Profile.Surface) != nullptr);
		TestTrue(FString(Expected.Name) + TEXT(": Belag hat einen Reibwert"), Settings.FindPhysicalMaterial(Profile.Surface) != nullptr);
		// Sonst fährt der Verkehr von Modul 055 neben den gemalten Spuren.
		for (const FString& Problem : USLLaneBuilder::FindProblems(Profile))
		{
			AddError(Problem);
		}
	}
	for (const FName Slot : { USLRoadMeshBuilder::MarkingSlot, USLRoadMeshBuilder::CurbSlot, USLRoadMeshBuilder::SidewalkSlot, USLRoadMeshBuilder::RailSlot })
	{
		TestTrue(Slot.ToString() + TEXT(" hat ein Material"), Settings.FindMaterial(Slot) != nullptr);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadPlanTest, "SL.World.011.Plan", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadPlanTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadMapTests;

	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	const USLRoadPlan* const Plan = USLRoadPlan::Load();
	if (!Net.IsValid() || Plan == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Plan"));
	int32 LightCount = 0;
	for (const FSLJunctionRecord& Junction : Net.Junctions)
	{
		LightCount += FSLRoadTestNet::CountLights(Junction);
	}
	Log.AddRange(TEXT("Strassenlaenge"), Net.Graph->GetRoadLengthCm() / 100000.0, TEXT("km"), USLRoadTool::MinPlannedLengthCm / 100000.0, 12.0);
	Log.AddRange(TEXT("Kreuzungen"), Net.Junctions.Num(), TEXT("Kreuzungen"), USLRoadTool::PlannedJunctionCount, USLRoadTool::PlannedJunctionCount);
	Log.AddRange(TEXT("Ampeln"), LightCount, TEXT("Ampeln"), USLRoadTool::PlannedLightCount, USLRoadTool::PlannedLightCount);
	for (const FString& Problem : Net.Problems)
	{
		AddError(Problem);
	}
	TestEqual(TEXT("Nicht erreichbare Fahrtrichtungen"), Net.Graph->FindUnreachableEdges().Num(), 0);
	TSet<ESLRoadKind> Kinds;
	for (const FSLRoadRecord& Road : Net.Roads)
	{
		Kinds.Add(Road.Profile.Kind);
	}
	TestEqual(TEXT("Alle Strassentypen kommen vor"), Kinds.Num(), 5);

	// Kein Baublock steht auf einer Fahrbahn. Seine Grenze ist der Bordstein.
	const FVector2D HalfBlock(FSLStreetDims::BlockLengthCm / 2.0 + FSLStreetDims::SidewalkWidthCm, FSLStreetDims::BlockWidthCm / 2.0 + FSLStreetDims::SidewalkWidthCm);
	double MinGapCm = MAX_dbl;
	const auto Measure = [&](const FVector& Place, double HalfWidthCm)
	{
		for (const FSLPlannedBlock& Block : Plan->Blocks)
		{
			const FVector2D Outside(FMath::Max(FMath::Abs(Place.X - Block.XM * 100.0) - HalfBlock.X, 0.0), FMath::Max(FMath::Abs(Place.Y - Block.YM * 100.0) - HalfBlock.Y, 0.0));
			MinGapCm = FMath::Min(MinGapCm, Outside.Size() - HalfWidthCm);
		}
	};
	for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
	{
		for (const FSLRoadPath::FRow& Row : Net.Paths[Index].Rows)
		{
			Measure(Row.Position, Net.Roads[Index].Profile.GetHalfWidthCm());
		}
	}
	for (const FSLJunctionRecord& Junction : Net.Junctions)
	{
		FSLJunctionShape Shape;
		FString Problem;
		if (!Shape.Make(Junction, Net.Rules, Problem))
		{
			continue;
		}
		for (int32 Arm = 0; Arm < Shape.Arms.Num(); ++Arm)
		{
			for (const FVector& Place : Shape.GetCorner(Arm))
			{
				Measure(Place, 0.0);
			}
		}
	}
	Log.AddRange(TEXT("Baubloecke"), Plan->Blocks.Num(), TEXT("Bloecke"), 1, 100);
	// Die Ecken des Blocks sind rund, dort liegt der Bordstein der Kreuzung bis 1,3 m innerhalb des Rechtecks.
	Log.AddRange(TEXT("Abstand Baublock zur Fahrbahn"), MinGapCm, TEXT("cm"), -1.0, 1000.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadGradeLimitTest, "SL.World.011.GradeLimit", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadGradeLimitTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadMapTests;

	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (!Net.IsValid())
	{
		return false;
	}
	double MaxCityGradePct = 0.0;
	double MaxDirtGradePct = 0.0;
	double MinHighwayRadiusCm = MAX_dbl;
	double MinMainRadiusCm = MAX_dbl;
	double MaxBumpCm = 0.0;
	for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
	{
		const FSLRoadRecord& Road = Net.Roads[Index];
		const FSLRoadPath& Path = Net.Paths[Index];
		for (const FString& Problem : Path.FindProblems(Road.Profile))
		{
			AddError(Road.Name + TEXT(": ") + Problem);
		}
		// Selbst gemessen, nicht aus Path.MaxGrade01.
		double GradePct = 0.0;
		for (int32 Row = 1; Row < Path.Rows.Num(); ++Row)
		{
			const FVector Way = Path.Rows[Row].Position - Path.Rows[Row - 1].Position;
			GradePct = FMath::Max(GradePct, 100.0 * FMath::Abs(Way.Z) / Way.Size2D());
		}
		double& MaxGradePct = Road.Profile.Kind == ESLRoadKind::Dirt ? MaxDirtGradePct : MaxCityGradePct;
		MaxGradePct = FMath::Max(MaxGradePct, GradePct);
		MinHighwayRadiusCm = Road.Profile.Kind == ESLRoadKind::Highway ? FMath::Min(MinHighwayRadiusCm, Path.MinRadiusCm) : MinHighwayRadiusCm;
		MinMainRadiusCm = Road.Profile.Kind == ESLRoadKind::Main ? FMath::Min(MinMainRadiusCm, Path.MinRadiusCm) : MinMainRadiusCm;
		MaxBumpCm = FMath::Max(MaxBumpCm, GetMaxBumpCm(Path.Rows));
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("GradeLimit"));
	Log.AddRange(TEXT("Steilste Strasse in der Stadt"), MaxCityGradePct, TEXT("%"), 0.0, 8.0);
	Log.AddRange(TEXT("Steilster Feldweg"), MaxDirtGradePct, TEXT("%"), 1.0, 12.0);
	Log.AddRange(TEXT("Engste Kurve der Autobahn"), FMath::Min(MinHighwayRadiusCm / 100.0, NoLimit), TEXT("m"), 400.0, NoLimit);
	Log.AddRange(TEXT("Engste Kurve einer Hauptstrasse"), FMath::Min(MinMainRadiusCm / 100.0, NoLimit), TEXT("m"), 60.0, NoLimit);
	Log.AddRange(TEXT("Groesster Knick der Fahrbahn unter einem Auto"), MaxBumpCm, TEXT("cm"), 0.0, 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadTerrainTest, "SL.World.011.Terrain", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadTerrainTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadMapTests;

	const USLRoadSettings& Settings = USLRoadGraphSubsystem::LoadSettings();
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	FSLTerrainMaps Maps;
	FString Problem;
	if (!Net.IsValid() || !USLHeightmapTool::LoadWorldMaps(Maps, Problem))
	{
		AddError(Problem);
		return false;
	}
	const FSLTerrainSpec Spec = USLHeightmapTool::GetWorldSpec();
	const double StartSec = FPlatformTime::Seconds();
	const int32 ChangedCount = FSLRoadTerrain::FitMaps(Maps, Spec, Net.Roads, Net.Junctions, Settings);
	const double FitSec = FPlatformTime::Seconds() - StartSec;

	FSLHeightGrid Grid;
	Grid.ColumnCount = Spec.GetVertexCount();
	Grid.RowCount = Grid.ColumnCount;
	Grid.SpacingCm = Spec.SpacingCm;
	Grid.FirstPoint = FVector2D(-(Grid.ColumnCount - 1) / 2.0 * Spec.SpacingCm);
	for (const uint16 Value : Maps.Heights)
	{
		Grid.HeightsCm.Add(Spec.GetHeightCm(Value));
	}

	// Unter der Fahrbahn darf nichts herausschauen, am Rand des Randstreifens keine Stufe sein.
	double MaxAboveCm = -MAX_dbl;
	double MaxGapCm = 0.0;
	for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
	{
		const double HalfCm = Net.Roads[Index].Profile.GetHalfWidthCm();
		for (const FSLRoadPath::FRow& Row : Net.Paths[Index].Rows)
		{
			for (const double SideCm : { -HalfCm, -HalfCm / 2.0, 0.0, HalfCm / 2.0, HalfCm })
			{
				const double AboveCm = GetGroundCm(Grid, Row.Position + Row.GetRight() * SideCm) - Row.Position.Z;
				MaxAboveCm = FMath::Max(MaxAboveCm, AboveCm);
				MaxGapCm = FMath::Max(MaxGapCm, -AboveCm);
			}
		}
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Terrain"));
	Log.AddRange(TEXT("Angepasste Punkte"), ChangedCount, TEXT("Punkte"), 1, NoLimit);
	Log.AddRange(TEXT("Dauer der Anpassung"), FitSec, TEXT("s"), 0.0, 60.0);
	Log.AddRange(TEXT("Hoechste Erde gegen die Fahrbahn"), MaxAboveCm, TEXT("cm"), -NoLimit, 0.0);
	Log.AddRange(TEXT("Groesster Spalt unter der Fahrbahn"), MaxGapCm, TEXT("cm"), 0.0, 40.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadRebuildTest, "SL.World.011.Rebuild", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadRebuildTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadMapTests;

	const FSLTestEditorWorld Test;
	UWorld& World = Test.GetWorld();
	const USLRoadPlan* const Plan = USLRoadPlan::Load();
	FString Problem = TEXT("Der Strassenplan in SourceData/011_Strassennetz ist nicht lesbar");
	const ASLRoadNetwork* const Network = Plan != nullptr ? USLRoadTool::Build(World, *Plan, Problem) : nullptr;
	if (Network == nullptr)
	{
		AddError(Problem);
		return false;
	}
	for (const FString& Entry : USLRoadTool::FindProblems(World))
	{
		AddError(Entry);
	}
	int32 LightCount = 0;
	for (TActorIterator<ASLTrafficLight> It(&World); It; ++It)
	{
		++LightCount;
	}
	TestEqual(TEXT("Ampeln in der Karte"), LightCount, USLRoadTool::PlannedLightCount);

	// Mitte der längsten Straße um 5 m zur Seite ziehen, wie von Hand im Editor.
	constexpr double MoveCm = 500.0;
	constexpr double SettleSec = 0.25;
	ASLRoadSpline* const Road = FindLongestRoad(World);
	USplineComponent* const Spline = Road != nullptr ? Road->FindComponentByClass<USplineComponent>() : nullptr;
	if (Spline == nullptr)
	{
		AddError(TEXT("Keine Strasse in der Testkarte"));
		return false;
	}
	if (Spline->GetNumberOfSplinePoints() < 3)
	{
		const double MiddleCm = Spline->GetSplineLength() / 2.0;
		Spline->AddSplinePointAtIndex(Spline->GetLocationAtDistanceAlongSpline(MiddleCm, ESplineCoordinateSpace::World), 1, ESplineCoordinateSpace::World);
		Road->Rebuild(/*bForce*/ false);
	}
	const int32 Point = Spline->GetNumberOfSplinePoints() / 2;
	const FVector OldPlace = Spline->GetLocationAtSplinePoint(Point, ESplineCoordinateSpace::World);
	const FVector Side = Spline->GetRightVectorAtSplinePoint(Point, ESplineCoordinateSpace::World).GetSafeNormal2D();
	const FVector LanePlace = GetNearestLanePlace(World, OldPlace + Side * 300.0);
	Spline->SetLocationAtSplinePoint(Point, OldPlace + Side * MoveCm, ESplineCoordinateSpace::World);
	TestFalse(TEXT("Die Strasse merkt die Aenderung"), Road->IsUpToDate(USLRoadGraphSubsystem::LoadSettings()));

	const double StartSec = FPlatformTime::Seconds();
	Road->Rebuild(/*bForce*/ false);
	const double RebuildSec = FPlatformTime::Seconds() - StartSec;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Rebuild"));
	Log.AddRange(TEXT("Neubau nach dem Verschieben, mit Wartezeit"), SettleSec + RebuildSec, TEXT("s"), 0.0, 1.0);
	TestTrue(TEXT("Danach passt alles zusammen"), Road->IsUpToDate(USLRoadGraphSubsystem::LoadSettings()));
	const FVector NewLanePlace = GetNearestLanePlace(World, LanePlace + Side * MoveCm);
	Log.AddTarget(TEXT("Verschiebung der Spur"), FVector::DotProduct(NewLanePlace - LanePlace, Side), TEXT("cm"), MoveCm, 0.02);

	// Das neue Mesh reicht bis zum verschobenen Punkt.
	const UStaticMeshComponent& Roadway = Road->GetRoadway();
	const UStaticMesh* const Mesh = Roadway.GetStaticMesh();
	const FBox Bounds = Mesh != nullptr ? Mesh->GetBoundingBox().TransformBy(Roadway.GetComponentTransform()) : FBox(ForceInit);
	const double BoundsErrorCm = Mesh != nullptr ? FMath::Sqrt(Bounds.ComputeSquaredDistanceToPoint(OldPlace + Side * MoveCm)) : MAX_dbl;
	Log.AddRange(TEXT("Mesh am verschobenen Punkt, Abstand"), BoundsErrorCm, TEXT("cm"), 0.0, 1.0);
	return true;
}

#endif
