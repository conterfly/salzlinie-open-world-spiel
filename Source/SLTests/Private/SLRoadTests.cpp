// Tests für Modul 011 (Straßennetz), die ohne Karte auskommen: Spuren, Wege, Ampeln und Brücken.
//
// Im Editor: Tools/Test.ps1 -Filter SL.World.011

#include "CoreMinimal.h"
#include "Async/TaskGraphInterfaces.h"
#include "Engine/World.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "SLJunctionShape.h"
#include "SLMeasureLog.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadSettings.h"
#include "SLRoadTestNet.h"
#include "SLServices.h"
#include "SLTestConditions.h"
#include "SLTestWorld.h"
#include "SLTrafficLight.h"

namespace SLRoadTests
{
	const TCHAR* const MeasureFolder = TEXT("011_Strassennetz");

	/** Obere Grenze in den Messwerten, wo nur die untere zählt. */
	constexpr double NoLimit = 1000000.0;

	/** Schnitt quer durch eine Fahrbahn: Lage eines Streifens links (-) und rechts (+) der Spur, in cm. */
	struct FCut
	{
		double Min = MAX_dbl;
		double Max = -MAX_dbl;

		double GetMiddle() const { return (Min + Max) / 2.0; }
		bool IsHit() const { return Min <= Max; }
	};

	/** Schneidet alle Dreiecke des Mesh nahe Place mit der senkrechten Ebene quer zu Direction. Ein Eintrag je Streifen. */
	TArray<FCut> CutRoadway(const FSLRoadMesh& Mesh, int32 VerticesPerBand, int32 BandCount, const FVector& Place, const FVector& Direction)
	{
		// Die Fahrbahn hat alle 3 m eine Querreihe, weiter weg liegt keine Kante des Schnitts.
		constexpr double ReachCm = 3000.0;
		const FVector Forward = Direction.GetSafeNormal2D();
		const FVector Right(-Forward.Y, Forward.X, 0.0);
		TArray<FCut> Cuts;
		Cuts.SetNum(BandCount);
		for (const FSLRoadMesh::FTriangle& Triangle : Mesh.Triangles)
		{
			const int32 Band = Triangle.Corners[0] / VerticesPerBand;
			if (Band >= BandCount || FVector::Dist2D(Mesh.Vertices[Triangle.Corners[0]].Position, Place) > ReachCm)
			{
				continue;
			}
			for (int32 Corner = 0; Corner < 3; ++Corner)
			{
				const FVector A = Mesh.Vertices[Triangle.Corners[Corner]].Position - Place;
				const FVector B = Mesh.Vertices[Triangle.Corners[(Corner + 1) % 3]].Position - Place;
				const double AlongA = FVector::DotProduct(A, Forward);
				const double AlongB = FVector::DotProduct(B, Forward);
				if (AlongA * AlongB > 0.0 || AlongA == AlongB)
				{
					continue;
				}
				const double Side = FMath::Lerp(FVector::DotProduct(A, Right), FVector::DotProduct(B, Right), AlongA / (AlongA - AlongB));
				Cuts[Band].Min = FMath::Min(Cuts[Band].Min, Side);
				Cuts[Band].Max = FMath::Max(Cuts[Band].Max, Side);
			}
		}
		return Cuts;
	}

	/** Mitte der Spur, wie man sie auf der Fahrbahn sieht: zwischen zwei Linien, ohne Linien zwischen Mitte und Rand der Fahrbahn. Bezug ist Place. */
	TOptional<double> FindPaintedMiddle(TConstArrayView<FSLRoadBand> Bands, TConstArrayView<FCut> Cuts, const FSLRoadProfile& Profile)
	{
		TOptional<double> Left;
		TOptional<double> Right;
		FCut All;
		for (int32 Band = 0; Band < Bands.Num(); ++Band)
		{
			if (!Cuts[Band].IsHit())
			{
				return TOptional<double>();
			}
			All.Min = FMath::Min(All.Min, Cuts[Band].Min);
			All.Max = FMath::Max(All.Max, Cuts[Band].Max);
			const double Middle = Cuts[Band].GetMiddle();
			if (Bands[Band].bIsLine && Middle < 0.0 && (!Left.IsSet() || Middle > Left.GetValue()))
			{
				Left = Middle;
			}
			if (Bands[Band].bIsLine && Middle > 0.0 && (!Right.IsSet() || Middle < Right.GetValue()))
			{
				Right = Middle;
			}
		}
		if (Left.IsSet() && Right.IsSet())
		{
			return (Left.GetValue() + Right.GetValue()) / 2.0;
		}
		// Man fährt rechts, die Mitte der Fahrbahn liegt also links.
		return All.GetMiddle() + (Profile.bOneWay ? 0.0 : (Profile.MedianWidthCm + Profile.LaneWidthCm) / 2.0);
	}

	/** Stellen, an denen dieser Weg gegen eine Spur führt. OutCheckedCount zählt die geprüften Stücke. */
	TArray<FVector> FindWrongWays(const FSLRoadGraph& Graph, const FSLRoadRoute& Route, int32& OutCheckedCount)
	{
		// Kurze Stücke gehören zu Spurwechseln oder engen Bögen, dort sagt die Richtung nichts aus.
		constexpr double MinPartCm = 200.0;
		constexpr double OnLaneCm = 10.0;
		TArray<FVector> Places;
		for (int32 Index = 1; Index < Route.Points.Num(); ++Index)
		{
			const FVector Way = Route.Points[Index] - Route.Points[Index - 1];
			if (Way.Size() < MinPartCm)
			{
				continue;
			}
			const FVector Middle = Route.Points[Index - 1] + Way / 2.0;
			const FSLLanePlace Lane = Graph.FindNearestLane(Middle);
			if (Graph.GetData().Lanes[Lane.Lane].Edge != INDEX_NONE && FVector::Dist(Lane.Position, Middle) < OnLaneCm)
			{
				++OutCheckedCount;
				// Ein Spurwechsel auf kurzer Strecke läuft schräg über die Spuren, aber nie zurück.
				if (FVector::DotProduct(Lane.Direction, Way) <= 0.0)
				{
					Places.Add(Middle);
				}
			}
		}
		return Places;
	}

	/** Übergänge des Wegs, die das Netz nicht erlaubt. Ein Spurwechsel auf derselben Straße ist erlaubt. */
	int32 CountForbiddenSteps(const FSLRoadGraphData& Data, const FSLRoadRoute& Route)
	{
		int32 Count = 0;
		for (int32 Index = 1; Index < Route.Lanes.Num(); ++Index)
		{
			const FSLRoadLane& From = Data.Lanes[Route.Lanes[Index - 1]];
			const FSLRoadLane& To = Data.Lanes[Route.Lanes[Index]];
			const bool bSameEdge = From.Edge != INDEX_NONE && From.Edge == To.Edge;
			const bool bFollows = MakeArrayView(Data.NextLanes).Slice(From.FirstNext, From.NextCount).Contains(Route.Lanes[Index]);
			Count += bSameEdge || bFollows ? 0 : 1;
		}
		return Count;
	}

	double GetLengthCm(const TArray<FVector>& Points)
	{
		double LengthCm = 0.0;
		for (int32 Index = 1; Index < Points.Num(); ++Index)
		{
			LengthCm += FVector::Dist(Points[Index - 1], Points[Index]);
		}
		return LengthCm;
	}

	struct FCost
	{
		double MeanMs = 0.0;
		double MaxMs = 0.0;
	};

	/** Zeit je Aufruf. Der schnellste von drei Durchgängen zählt, damit andere Programme das Ergebnis nicht verfälschen. */
	FCost MeasureCost(int32 Count, TFunctionRef<void(int32)> Call)
	{
		constexpr int32 PassCount = 3;
		TArray<double> BestMs;
		BestMs.Init(MAX_dbl, Count);
		for (int32 Pass = 0; Pass < PassCount; ++Pass)
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const double StartSec = FPlatformTime::Seconds();
				Call(Index);
				BestMs[Index] = FMath::Min(BestMs[Index], (FPlatformTime::Seconds() - StartSec) * 1000.0);
			}
		}
		FCost Cost;
		for (const double Ms : BestMs)
		{
			Cost.MeanMs += Ms / Count;
			Cost.MaxMs = FMath::Max(Cost.MaxMs, Ms);
		}
		return Cost;
	}

	/** Zeit für 100 Fragen am selben Ort. Eine einzelne ist kürzer als die Auflösung der Uhr. */
	double MeasureNearest(const FSLRoadGraph& Graph, const TArray<FVector>& Places)
	{
		return MeasureCost(Places.Num(), [&Graph, &Places](int32 Index)
		{
			for (int32 Repeat = 0; Repeat < 100; ++Repeat)
			{
				Graph.FindNearestLane(Places[Index]);
			}
		}).MeanMs;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadLaneAccuracyTest, "SL.World.011.LaneAccuracy", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadLaneAccuracyTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadTests;

	constexpr int32 PointCount = 500;
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (!Net.IsValid())
	{
		return false;
	}
	const FSLRoadGraphData& Data = Net.Graph->GetData();

	// Je Straße einmal bauen, danach viele Stellen messen.
	TArray<FSLRoadMesh> Meshes;
	for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
	{
		Meshes.Add(USLRoadMeshBuilder::BuildRoadway(Net.Paths[Index], Net.Roads[Index].Profile));
	}

	FRandomStream Random(FSLTestConditions::RandomSeed);
	double MaxErrorCm = 0.0;
	int32 MeasuredCount = 0;
	TSet<ESLRoadKind> SeenKinds;
	for (int32 Index = 0; Index < PointCount; ++Index)
	{
		const int32 RoadIndex = Random.RandHelper(Net.Roads.Num());
		const FSLRoadProfile& Profile = Net.Roads[RoadIndex].Profile;
		const TArray<FSLRoadPath::FRow>& Rows = Net.Paths[RoadIndex].Rows;
		const FSLRoadPath::FRow& Row = Rows[Random.RandRange(1, Rows.Num() - 2)];

		// Irgendwo auf einer Fahrspur, nicht auf dem Mittelstreifen: Dort ist die nächste Spur eindeutig.
		const double InnerCm = Profile.bOneWay ? -Profile.LaneWidthCm / 2.0 : Profile.MedianWidthCm / 2.0;
		const double SideCm = InnerCm + Random.FRandRange(0.1f, 0.9f) * Profile.LaneCount * Profile.LaneWidthCm;
		const FVector Place = Row.Position + Row.GetRight() * (!Profile.bOneWay && Random.RandHelper(2) == 0 ? -SideCm : SideCm);
		const FSLLanePlace Lane = Net.Graph->FindNearestLane(Place);
		if (Lane.Lane == INDEX_NONE || Data.Lanes[Lane.Lane].Edge == INDEX_NONE)
		{
			AddError(FString::Printf(TEXT("%s: Bei %.0f m liegt keine Spur der Strasse"), *Net.Roads[RoadIndex].Name, Row.DistanceCm / 100.0));
			continue;
		}

		const TArray<FSLRoadBand> Bands = USLRoadMeshBuilder::MakeBands(Profile);
		// Eine Reihe mehr an jedem Ende für die Überlappung, zwei Ecken je Reihe.
		const TArray<FCut> Cuts = CutRoadway(Meshes[RoadIndex], 2 * (Rows.Num() + 2), Bands.Num(), Lane.Position, Lane.Direction);
		const TOptional<double> Middle = FindPaintedMiddle(Bands, Cuts, Profile);
		if (!Middle.IsSet())
		{
			AddError(FString::Printf(TEXT("%s: Bei %.0f m hat die Fahrbahn ein Loch"), *Net.Roads[RoadIndex].Name, Row.DistanceCm / 100.0));
			continue;
		}
		++MeasuredCount;
		SeenKinds.Add(Profile.Kind);
		MaxErrorCm = FMath::Max(MaxErrorCm, FMath::Abs(Middle.GetValue()));
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("LaneAccuracy"));
	Log.AddRange(TEXT("Gemessene Punkte"), MeasuredCount, TEXT("Punkte"), PointCount, PointCount);
	Log.AddRange(TEXT("Spurmitte gegen Fahrbahnbild"), MaxErrorCm, TEXT("cm"), 0.0, 5.0);
	TestTrue(TEXT("Mindestens vier Strassentypen gemessen"), SeenKinds.Num() >= 4);

	// Straße, Kreuzung und nächste Straße müssen genau aneinanderstoßen, auch in der Höhe.
	double MaxGapCm = 0.0;
	for (const FSLRoadLane& Lane : Data.Lanes)
	{
		const FVector End(Data.GetPoints(Lane).Last());
		for (int32 Next = 0; Next < Lane.NextCount; ++Next)
		{
			MaxGapCm = FMath::Max(MaxGapCm, FVector::Dist(End, FVector(Data.GetPoints(Data.Lanes[Data.NextLanes[Lane.FirstNext + Next]])[0])));
		}
	}
	Log.AddRange(TEXT("Luecke zwischen zwei Spuren"), MaxGapCm, TEXT("cm"), 0.0, 2.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadRouteFoundTest, "SL.World.011.RouteFound", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadRouteFoundTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadTests;

	constexpr int32 RouteCount = 200;
	constexpr double MaxRouteMs = 2.0;
	constexpr double MaxLaneMs = 0.005;
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (!Net.IsValid())
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("RouteFound"));
	FRandomStream Random(FSLTestConditions::RandomSeed);
	TArray<FVector> Places;
	for (int32 Index = 0; Index < 2 * RouteCount; ++Index)
	{
		Places.Add(Net.GetRandomPlace(Random, 1000.0));
	}

	// Welt ohne eine einzige geladene Straße: Das Netz reicht für alle Anfragen.
	const FSLTestWorld World;
	USLRoadGraphSubsystem* const Subsystem = World.GetWorld()->GetSubsystem<USLRoadGraphSubsystem>();
	if (Subsystem != nullptr)
	{
		// Die leere Testwelt startet kein Spiel, erst dabei meldet sich das Netz an.
		Subsystem->OnWorldBeginPlay(*World.GetWorld());
	}
	const ISLRoadGraph* const Service = USLServices::Find<ISLRoadGraph>(World.GetWorld());
	if (Subsystem == nullptr || Service != Subsystem)
	{
		AddError(TEXT("USLRoadGraphSubsystem ist nicht als ISLRoadGraph angemeldet"));
		return false;
	}
	TestTrue(TEXT("Ohne Netz gibt es keine Spur"), Service->GetNearestLane(FVector::ZeroVector).LaneId == INDEX_NONE);
	TestTrue(TEXT("Ohne Netz gibt es keinen Weg"), Service->FindRoute(Places[0], Places[1]).IsEmpty());
	Subsystem->SetGraph(Net.Graph);

	int32 FoundCount = 0;
	double MaxEndCm = 0.0;
	for (int32 Index = 0; Index < RouteCount; ++Index)
	{
		const TArray<FVector> Points = Service->FindRoute(Places[2 * Index], Places[2 * Index + 1]);
		if (Points.Num() >= 2)
		{
			++FoundCount;
			MaxEndCm = FMath::Max3(MaxEndCm, FVector::Dist(Points[0], Service->GetNearestLane(Places[2 * Index]).Position),
				FVector::Dist(Points.Last(), Service->GetNearestLane(Places[2 * Index + 1]).Position));
		}
	}
	Log.AddRange(TEXT("Gefundene Wege"), FoundCount, TEXT("Wege"), RouteCount, RouteCount);
	Log.AddRange(TEXT("Abstand der Enden von der naechsten Spur"), MaxEndCm, TEXT("cm"), 0.0, 5.0);

	const FCost Small = MeasureCost(RouteCount, [&](int32 Index) { Net.Graph->FindRoute(Places[2 * Index], Places[2 * Index + 1]); });
	Log.AddRange(TEXT("Laengste Suche in L_Veyara"), Small.MaxMs, TEXT("ms"), 0.0, MaxRouteMs);
	Log.AddRange(TEXT("Naechste Spur in L_Veyara, 100-mal"), MeasureNearest(*Net.Graph, Places), TEXT("ms"), 0.0, 100.0 * MaxLaneMs);

	// RequestRoute rechnet im Hintergrund und meldet sich auf dem Spielthread.
	TArray<FVector> Answer;
	bool bAnswered = false;
	Service->RequestRoute(Places[0], Places[1], [&Answer, &bAnswered](TArray<FVector> Points)
	{
		Answer = MoveTemp(Points);
		bAnswered = IsInGameThread();
	});
	TestFalse(TEXT("RequestRoute haelt das Spiel nicht an"), bAnswered);
	const double GiveUpSec = FPlatformTime::Seconds() + 5.0;
	while (!bAnswered && FPlatformTime::Seconds() < GiveUpSec)
	{
		FPlatformProcess::Sleep(0.001f);
		FTaskGraphInterface::Get().ProcessThreadUntilIdle(ENamedThreads::GameThread);
	}
	TestTrue(TEXT("RequestRoute antwortet auf dem Spielthread"), bAnswered);
	TestTrue(TEXT("RequestRoute findet denselben Weg wie FindRoute"), Answer == Service->FindRoute(Places[0], Places[1]));

	// So groß wie der Endausbau: rund 900 km Straße, Wege quer hindurch.
	const FSLRoadTestNet Big = FSLRoadTestNet::MakeGrid(*this, /*CountPerSide*/ 80, /*SpacingCm*/ 10000.0);
	if (!Big.IsValid())
	{
		return false;
	}
	// Entlang der Straßen gemessen. Weiter als 15 km liegen auch im fertigen Spiel nur wenige Ziele auseinander.
	constexpr double MinWayCm = 1200000.0;
	constexpr double MaxWayCm = 1500000.0;
	TArray<TPair<FVector, FVector>> Ways;
	TArray<FVector> Starts;
	double TotalCm = 0.0;
	int32 BigFoundCount = 0;
	while (Ways.Num() < RouteCount)
	{
		const FVector From = Big.GetRandomPlace(Random, 500.0);
		const FVector To = Big.GetRandomPlace(Random, 500.0);
		const double WayCm = FMath::Abs(From.X - To.X) + FMath::Abs(From.Y - To.Y);
		if (WayCm >= MinWayCm && WayCm <= MaxWayCm)
		{
			Ways.Emplace(From, To);
			Starts.Add(From);
			const FSLRoadRoute Route = Big.Graph->FindRoute(From, To);
			BigFoundCount += Route.Points.Num() >= 2 ? 1 : 0;
			TotalCm += GetLengthCm(Route.Points);
		}
	}
	const FCost Long = MeasureCost(RouteCount, [&](int32 Index) { Big.Graph->FindRoute(Ways[Index].Key, Ways[Index].Value); });
	Log.AddRange(TEXT("Laenge des grossen Netzes"), Big.Graph->GetRoadLengthCm() / 100000.0, TEXT("km"), 600.0, 1000.0);
	Log.AddRange(TEXT("Gefundene Wege im grossen Netz"), BigFoundCount, TEXT("Wege"), RouteCount, RouteCount);
	Log.AddRange(TEXT("Mittlere Weglaenge im grossen Netz"), TotalCm / RouteCount / 100000.0, TEXT("km"), 12.0, 16.0);
	Log.AddRange(TEXT("Mittlere Suche im grossen Netz"), Long.MeanMs, TEXT("ms"), 0.0, MaxRouteMs);
	Log.AddRange(TEXT("Laengste Suche im grossen Netz"), Long.MaxMs, TEXT("ms"), 0.0, MaxRouteMs);
	Log.AddRange(TEXT("Naechste Spur im grossen Netz, 100-mal"), MeasureNearest(*Big.Graph, Starts), TEXT("ms"), 0.0, 100.0 * MaxLaneMs);
	Log.AddRange(TEXT("Speicher des grossen Netzes"), Big.Graph->GetAllocatedSize() / (1024.0 * 1024.0), TEXT("MB"), 0.0, 150.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadRouteLegalTest, "SL.World.011.RouteLegal", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadRouteLegalTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadTests;

	constexpr int32 RouteCount = 200;
	const FSLRoadTestNet Nets[] = { FSLRoadTestNet::MakeVeyara(*this), FSLRoadTestNet::MakeGrid(*this, /*CountPerSide*/ 9, /*SpacingCm*/ 10000.0) };
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("RouteLegal"));
	TArray<FVector> WrongPlaces;
	int32 ForbiddenCount = 0;
	int32 CheckedCount = 0;
	int32 OneWayCount = 0;
	int32 DetourCount = 0;
	for (const FSLRoadTestNet& Net : Nets)
	{
		if (!Net.IsValid())
		{
			return false;
		}
		const FSLRoadGraphData& Data = Net.Graph->GetData();
		FRandomStream Random(FSLTestConditions::RandomSeed);
		for (int32 Index = 0; Index < RouteCount; ++Index)
		{
			const FSLRoadRoute Route = Net.Graph->FindRoute(Net.GetRandomPlace(Random, 500.0), Net.GetRandomPlace(Random, 500.0));
			WrongPlaces.Append(FindWrongWays(*Net.Graph, Route, CheckedCount));
			ForbiddenCount += CountForbiddenSteps(Data, Route);
			for (const int32 Edge : Route.Edges)
			{
				OneWayCount += Data.Edges[Edge].Reverse == INDEX_NONE ? 1 : 0;
			}
		}

		// Gegen jede Einbahnstraße: Vom Ende zum Anfang führt nur ein Umweg.
		for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
		{
			const TArray<FSLRoadPath::FRow>& Rows = Net.Paths[Index].Rows;
			if (!Net.Roads[Index].Profile.bOneWay || Rows.Num() < 4)
			{
				continue;
			}
			const FSLRoadRoute Route = Net.Graph->FindRoute(Rows[Rows.Num() - 2].Position, Rows[1].Position);
			const double AlongCm = Rows[Rows.Num() - 2].DistanceCm - Rows[1].DistanceCm;
			TestTrue(Net.Roads[Index].Name + TEXT(": Umweg statt Gegenrichtung"), Route.Points.Num() >= 2 && GetLengthCm(Route.Points) > 2.0 * AlongCm);
			WrongPlaces.Append(FindWrongWays(*Net.Graph, Route, CheckedCount));
			++DetourCount;
		}
	}
	Log.AddRange(TEXT("Gepruefte Stuecke"), CheckedCount, TEXT("Stuecke"), 2 * RouteCount, NoLimit);
	Log.AddRange(TEXT("Fahrten durch Einbahnstrassen"), OneWayCount, TEXT("Fahrten"), 1, NoLimit);
	Log.AddRange(TEXT("Umwege um Einbahnstrassen"), DetourCount, TEXT("Wege"), 1, NoLimit);
	for (const FVector& Place : WrongPlaces)
	{
		AddInfo(FString::Printf(TEXT("Gegen die Fahrtrichtung bei %.0f, %.0f, %.0f"), Place.X, Place.Y, Place.Z));
	}
	Log.AddRange(TEXT("Stuecke gegen die Fahrtrichtung"), WrongPlaces.Num(), TEXT("Stuecke"), 0.0, 0.0);
	Log.AddRange(TEXT("Verbotene Uebergaenge"), ForbiddenCount, TEXT("Uebergaenge"), 0.0, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadJunctionPhasesTest, "SL.World.011.JunctionPhases", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadJunctionPhasesTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadTests;

	constexpr double TestSec = 600.0;
	constexpr double StepSec = 0.1;
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (!Net.IsValid())
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("JunctionPhases"));
	int32 LightCount = 0;
	int32 ConflictCount = 0;
	int32 MissingYellowCount = 0;
	int32 FewestGreens = MAX_int32;
	double MinGreenSec = MAX_dbl;
	double MaxGreenSec = 0.0;
	double MinClearSec = MAX_dbl;
	for (const FSLJunctionRecord& Junction : Net.Junctions)
	{
		const int32 Node = Net.Graph->FindNode(Junction.Id);
		if (!Junction.bHasLights)
		{
			TestTrue(Junction.Name + TEXT(" ohne Ampel"), Net.Graph->GetSignal(Node, 0, 0.0) == ESLSignal::None);
			continue;
		}
		const int32 ArmCount = Junction.Arms.Num();
		LightCount += FSLRoadTestNet::CountLights(Junction);

		struct FArmState
		{
			double GreenSinceSec = 0.0;
			int32 GreenCount = 0;
			ESLSignal Last = ESLSignal::None;
		};
		TArray<FArmState> States;
		States.SetNum(ArmCount);
		double LastBusySec = -MAX_dbl;
		int32 LastBusyArm = INDEX_NONE;
		for (int32 Step = 0; Step <= FMath::RoundToInt32(TestSec / StepSec); ++Step)
		{
			const double NowSec = Step * StepSec;
			for (int32 Arm = 0; Arm < ArmCount; ++Arm)
			{
				FArmState& State = States[Arm];
				const ESLSignal Signal = Net.Graph->GetSignal(Node, Arm, NowSec);
				const auto Crosses = [&Junction, Arm](int32 Other)
				{
					return Other != INDEX_NONE && FMath::Abs(FMath::Abs(FMath::FindDeltaAngleDegrees(Junction.Arms[Arm].YawDeg, Junction.Arms[Other].YawDeg)) - 180.0) > 45.0;
				};
				if (Signal != ESLSignal::Red)
				{
					for (int32 Other = 0; Other < Arm; ++Other)
					{
						ConflictCount += Crosses(Other) && Net.Graph->GetSignal(Node, Other, NowSec) != ESLSignal::Red ? 1 : 0;
					}
					// Zeit, in der die Kreuzung nach der vorigen Richtung leer wird.
					if (State.Last == ESLSignal::Red && Crosses(LastBusyArm))
					{
						MinClearSec = FMath::Min(MinClearSec, NowSec - LastBusySec);
					}
					LastBusySec = NowSec;
					LastBusyArm = Arm;
				}
				if (Signal == ESLSignal::Green && State.Last == ESLSignal::Red)
				{
					State.GreenSinceSec = NowSec;
					++State.GreenCount;
				}
				if (Signal == ESLSignal::Yellow && State.Last == ESLSignal::Green && State.GreenCount > 0)
				{
					MinGreenSec = FMath::Min(MinGreenSec, NowSec - State.GreenSinceSec);
					MaxGreenSec = FMath::Max(MaxGreenSec, NowSec - State.GreenSinceSec);
				}
				MissingYellowCount += State.Last == ESLSignal::Green && Signal == ESLSignal::Red ? 1 : 0;
				State.Last = Signal;
			}
		}
		for (const FArmState& State : States)
		{
			FewestGreens = FMath::Min(FewestGreens, State.GreenCount);
		}
	}
	Log.AddRange(TEXT("Ampeln"), LightCount, TEXT("Ampeln"), 60, 60);
	Log.AddRange(TEXT("Gruen oder Gelb fuer kreuzende Richtungen"), ConflictCount, TEXT("Faelle"), 0.0, 0.0);
	Log.AddRange(TEXT("Wechsel von Gruen auf Rot ohne Gelb"), MissingYellowCount, TEXT("Faelle"), 0.0, 0.0);
	Log.AddRange(TEXT("Gruenphasen je Richtung in 10 min, mindestens"), FewestGreens, TEXT("Phasen"), 5, 20);
	Log.AddTarget(TEXT("Kuerzeste Gruenphase"), MinGreenSec, TEXT("s"), Net.Rules.GreenSec, 0.01);
	Log.AddTarget(TEXT("Laengste Gruenphase"), MaxGreenSec, TEXT("s"), Net.Rules.GreenSec, 0.01);
	Log.AddRange(TEXT("Alles-Rot"), MinClearSec, TEXT("s"), Net.Rules.AllRedSec - StepSec, Net.Rules.AllRedSec + 2.0 * StepSec);
	TestTrue(TEXT("Zeiten nach Vorgabe: 25 s, 3 s, 1 s"), Net.Rules.GreenSec == 25.0 && Net.Rules.YellowSec == 3.0 && Net.Rules.AllRedSec == 1.0);

	// Die Ampel im Spiel zeigt, was das Netz sagt.
	const FSLTestWorld World;
	USLRoadGraphSubsystem* const Roads = World.GetWorld()->GetSubsystem<USLRoadGraphSubsystem>();
	Roads->SetGraph(Net.Graph);
	const FSLJunctionRecord* const Junction = Net.Junctions.FindByPredicate([](const FSLJunctionRecord& Entry) { return Entry.bHasLights; });
	ASLTrafficLight* const Light = World.GetWorld()->SpawnActorDeferred<ASLTrafficLight>(ASLTrafficLight::StaticClass(), FTransform::Identity);
	if (Junction == nullptr || Light == nullptr)
	{
		AddError(TEXT("Keine Ampel in der Testwelt"));
		return false;
	}
	Light->SetUp(Junction->Id, 0, USLRoadGraphSubsystem::LoadSettings());
	Light->FinishSpawning(FTransform::Identity);
	if (!Light->HasActorBegunPlay())
	{
		Light->DispatchBeginPlay();
	}
	const ESLSignal Expected = Net.Graph->GetSignal(Net.Graph->FindNode(Junction->Id), 0, World.GetWorld()->GetTimeSeconds());
	TestTrue(TEXT("ASLTrafficLight zeigt den Zustand aus dem Netz"), Light->GetShownSignal() == Expected && Expected != ESLSignal::None);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadYieldTest, "SL.World.011.Yield", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadYieldTest::RunTest(const FString& Parameters)
{
	using namespace SLRoadTests;

	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	if (!Net.IsValid())
	{
		return false;
	}
	double MinRadiusCm = MAX_dbl;
	int32 CrossingCount = 0;
	int32 UnclearCount = 0;
	const auto Meet = [](const TArray<FVector>& A, const TArray<FVector>& B)
	{
		for (int32 IndexA = 1; IndexA < A.Num(); ++IndexA)
		{
			for (int32 IndexB = 1; IndexB < B.Num(); ++IndexB)
			{
				FVector Crossing;
				if (FMath::SegmentIntersection2D(A[IndexA - 1], A[IndexA], B[IndexB - 1], B[IndexB], Crossing))
				{
					return true;
				}
			}
		}
		return false;
	};
	for (const FSLJunctionRecord& Junction : Net.Junctions)
	{
		FSLJunctionShape Shape;
		FString Problem;
		if (!Shape.Make(Junction, Net.Rules, Problem))
		{
			AddError(Problem);
			continue;
		}
		for (int32 A = 0; A < Shape.Lanes.Num(); ++A)
		{
			const FSLJunctionLane& Lane = Shape.Lanes[A];
			MinRadiusCm = Lane.Turn == ESLTurn::Straight ? MinRadiusCm : FMath::Min(MinRadiusCm, Lane.RadiusCm);
			for (int32 B = 0; B < A; ++B)
			{
				const FSLJunctionLane& Other = Shape.Lanes[B];
				const bool bTogether = !Junction.bHasLights || Shape.Arms[Lane.FromArm].Phase == Shape.Arms[Other.FromArm].Phase;
				if (Lane.FromArm != Other.FromArm && bTogether && Meet(Lane.Points, Other.Points))
				{
					++CrossingCount;
					if (Lane.Yields.Contains(B) == Other.Yields.Contains(A))
					{
						++UnclearCount;
						AddInfo(FString::Printf(TEXT("%s: Arm %d nach %d und Arm %d nach %d"), *Junction.Name, Lane.FromArm, Lane.ToArm, Other.FromArm, Other.ToArm));
					}
				}
			}
		}
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Yield"));
	Log.AddRange(TEXT("Engste Abbiegespur"), MinRadiusCm / 100.0, TEXT("m"), 8.0, 1000.0);
	Log.AddRange(TEXT("Kreuzende Spuren"), CrossingCount, TEXT("Paare"), 1, NoLimit);
	Log.AddRange(TEXT("Paare ohne eindeutige Vorfahrt"), UnclearCount, TEXT("Paare"), 0.0, 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLRoadBridgeTest, "SL.World.011.Bridge", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLRoadBridgeTest::RunTest(const FString& Parameters)
{
	constexpr double BridgeCm = 600.0;
	constexpr double HalfWayCm = 30000.0;

	// Zwei Straßen kreuzen sich in der Karte, aber 6 m übereinander.
	FSLRoadTestNet Net;
	Net.Rules = USLRoadGraphSubsystem::LoadSettings().MakeRules();
	const TPair<FVector, FVector> Ways[] = { { FVector(-HalfWayCm, 0.0, 0.0), FVector(HalfWayCm, 0.0, 0.0) }, { FVector(0.0, -HalfWayCm, BridgeCm), FVector(0.0, HalfWayCm, BridgeCm) } };
	for (const TPair<FVector, FVector>& Way : Ways)
	{
		FSLRoadRecord& Road = Net.Roads.AddDefaulted_GetRef();
		Road.Id = FGuid::NewGuid();
		Road.Name = TEXT("Strasse");
		Road.Profile = FSLRoadTestNet::LoadProfile(*this, TEXT("Main"));
		Road.Knots = FSLRoadPath::MakeKnots({ Way.Key, Way.Value });
	}
	Net.Build();

	for (int32 Side = -20; Side <= 20; ++Side)
	{
		const FVector Offset(Side * 20.0, Side * 15.0, 0.0);
		const FSLLanePlace Below = Net.Graph->FindNearestLane(Offset + FVector(0.0, 0.0, 50.0));
		const FSLLanePlace Above = Net.Graph->FindNearestLane(Offset + FVector(0.0, 0.0, BridgeCm + 50.0));
		TestTrue(TEXT("Unter der Bruecke gilt die untere Strasse"), FMath::Abs(Below.Position.Z) < 1.0 && FMath::Abs(Below.Direction.X) > 0.99);
		TestTrue(TEXT("Auf der Bruecke gilt die obere Strasse"), FMath::Abs(Above.Position.Z - BridgeCm) < 1.0 && FMath::Abs(Above.Direction.Y) > 0.99);
	}
	TestTrue(TEXT("Von der Bruecke fuehrt kein Weg auf die Strasse darunter"),
		Net.Graph->FindRoute(FVector(0.0, -HalfWayCm / 2.0, BridgeCm), FVector(HalfWayCm / 2.0, 0.0, 0.0)).Points.IsEmpty());
	return true;
}

#endif
