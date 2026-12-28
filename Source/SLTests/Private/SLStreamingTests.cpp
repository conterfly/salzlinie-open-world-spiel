// Tests für Modul 010 (World Partition).
//
// Im Editor:   Tools/Test.ps1 -Filter SL.World.010.Rules und SL.World.010.CellSize
// Im Spiel:    Tools/Test.ps1 -Filter SL.World.010.Drive250 -Game, ebenso Preload, MemoryCap, UnloadAll und HlodSwap

#include "CoreMinimal.h"
#include "Algo/BinarySearch.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "SLHlodSwapWatch.h"
#include "SLMeasure.h"
#include "SLMeasureLog.h"
#include "SLServices.h"
#include "SLStreamingDrive.h"
#include "SLStreamingPredictor.h"
#include "SLStreamingSettings.h"
#include "SLStreamingSubsystem.h"
#include "SLTestRoadGraph.h"
#include "SLTestWorld.h"
#include "SLTrackMapTool.h"

#if WITH_EDITOR
#include "FileHelpers.h"
#include "HAL/FileManager.h"
#include "GameFramework/PlayerStart.h"
#include "Grid/PCGPartitionActor.h"
#include "LandscapeProxy.h"
#include "LandscapeStreamingProxy.h"
#include "Misc/PackageName.h"
#include "SLBlockTool.h"
#include "SLBuilding.h"
#include "SLMapTool.h"
#include "SLPartitionAssets.h"
#include "SLPartitionAudit.h"
#include "SLPartitionSetup.h"
#include "SLPostProcessBase.h"
#include "SLSkyRig.h"
#include "SLStreetBlock.h"
#endif

#if WITH_DEV_AUTOMATION_TESTS

namespace SLStreamingTests
{
	const TCHAR* const MeasureFolder = TEXT("010_World-Partition");
	constexpr double KmhToCmPerSec = 100.0 / 3.6;
	constexpr double FrameSec = 1.0 / 60.0;

	/** Fährt den Weg in Bildern von 1/60 s ab. */
	void Drive(USLStreamingPredictor& Predictor, double Seconds, TFunctionRef<FVector(double)> GetLocation)
	{
		for (int32 Frame = 0; Frame <= FMath::RoundToInt32(Seconds / FrameSec); ++Frame)
		{
			Predictor.Track(GetLocation(Frame * FrameSec), FrameSec);
		}
	}

	/** Größter Abstand zwischen Vorhersage und wirklichem Weg nach derselben Zeit. */
	double GetMaxErrorCm(TConstArrayView<FVector> Path, double NowSec, double LookAheadSec, TFunctionRef<FVector(double)> GetLocation)
	{
		double MaxErrorCm = 0.0;
		for (int32 Index = 0; Index < Path.Num(); ++Index)
		{
			const double AtSec = NowSec + LookAheadSec * (Index + 1) / Path.Num();
			MaxErrorCm = FMath::Max(MaxErrorCm, FVector::Dist2D(Path[Index], GetLocation(AtSec)));
		}
		return MaxErrorCm;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingPredictTest,
	"SL.World.010.Predict",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FSLStreamingPredictTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double MaxCostMs = 0.05;
	const USLStreamingSettings& Settings = *GetDefault<USLStreamingSettings>();
	const FSLTestWorld World;
	const ISLRoadGraph& NoRoads = *USLServices::Find<ISLRoadGraph>(World.GetWorld());
	USLStreamingPredictor* const Predictor = NewObject<USLStreamingPredictor>();
	Predictor->Configure(Settings);

	// Gerade mit 250 km/h, dabei schnell steigend: Höhen zählen nicht.
	const auto Straight = [](double Sec) { return FVector(250.0 * KmhToCmPerSec * Sec, 0.0, 2000.0 * Sec); };
	Drive(*Predictor, 5.0, Straight);
	TArray<FVector> Path = Predictor->PredictPath(NoRoads);
	TestEqual(TEXT("Tempo auf der Geraden in km/h"), Predictor->GetSpeedKmh(), 250.0, 0.5);
	if (!TestTrue(TEXT("Bei 250 km/h gibt es eine Vorhersage"), Path.Num() > 1))
	{
		return false;
	}
	TestEqual(TEXT("Letzter Ort nach 4 s, Weg in m"), (Path.Last().X - Straight(5.0).X) / 100.0, 277.8, 1.0);
	TestTrue(TEXT("Abstand der Orte hoechstens StepM"), Path[1].X - Path[0].X <= Settings.StepM * 100.0 + 0.1);
	TestTrue(TEXT("Lage auf der Geraden, Abweichung unter 1 m"), GetMaxErrorCm(Path, 5.0, Settings.LookAheadSec, Straight) < 100.0);

	// Kreis mit 100 m Radius und 60 km/h: Ohne Straße gilt die Kurve, die gerade gefahren wird.
	constexpr double RadiusCm = 10000.0;
	const auto Circle = [](double Sec)
	{
		const double Angle = 60.0 * KmhToCmPerSec * Sec / RadiusCm;
		return FVector(RadiusCm * FMath::Cos(Angle), RadiusCm * FMath::Sin(Angle), 0.0);
	};
	Predictor->Reset();
	Drive(*Predictor, 10.0, Circle);
	Path = Predictor->PredictPath(NoRoads);
	TestTrue(TEXT("Bei 60 km/h gibt es eine Vorhersage"), !Path.IsEmpty());
	double ErrorCm = GetMaxErrorCm(Path, 10.0, Settings.LookAheadSec, Circle);
	AddInfo(FString::Printf(TEXT("Kurve ohne Strasse: Abweichung %.1f m nach 4 s"), ErrorCm / 100.0));
	TestTrue(TEXT("Kurve ohne Strasse unter 20 m daneben"), ErrorCm < 2000.0);

	// Gerade auf die Kurve zu: Nur die Straße weiß, dass es dort nach Süden geht.
	USLTestRoadGraph* const Roads = NewObject<USLTestRoadGraph>();
	Roads->RadiusCm = 30000.0;
	const auto Tangent = [Roads](double Sec) { return FVector(Roads->RadiusCm, (Sec - 2.0) * 100.0 * KmhToCmPerSec, 0.0); };
	const auto OnRoad = [Roads](double Sec)
	{
		const double Angle = (Sec - 2.0) * 100.0 * KmhToCmPerSec / Roads->RadiusCm;
		return FVector(Roads->RadiusCm * FMath::Cos(Angle), Roads->RadiusCm * FMath::Sin(Angle), 0.0);
	};
	Predictor->Reset();
	Drive(*Predictor, 2.0, Tangent);
	ErrorCm = GetMaxErrorCm(Predictor->PredictPath(*Roads), 2.0, Settings.LookAheadSec, OnRoad);
	AddInfo(FString::Printf(TEXT("Kurve mit Strasse: Abweichung %.1f m nach 4 s"), ErrorCm / 100.0));
	TestTrue(TEXT("Folgt der Strasse, hoechstens 10 m daneben"), ErrorCm < 1000.0);

	// Auf der Gegenspur geht es rückwärts weiter, quer zur Straße geradeaus.
	Roads->RadiusCm = 0.0;
	Predictor->Reset();
	Drive(*Predictor, 2.0, [&Straight](double Sec) { return -Straight(Sec); });
	Path = Predictor->PredictPath(*Roads);
	TestTrue(TEXT("Gegenspur"), !Path.IsEmpty() && Path.Last().X < -Straight(5.0).X);
	Predictor->Reset();
	Drive(*Predictor, 2.0, [&Straight](double Sec) { const double WayCm = Straight(Sec - 2.0).X; return FVector(0.0, WayCm, 0.0); });
	Path = Predictor->PredictPath(*Roads);
	TestTrue(TEXT("Quer ueber die Strasse geht es geradeaus"), !Path.IsEmpty() && FMath::Abs(Path.Last().X) < 1.0 && Path.Last().Y > 20000.0);

	// Stand, langsame Fahrt, Ortswechsel und ungültige Orte.
	Predictor->Reset();
	Drive(*Predictor, 2.0, [](double Sec) { return FVector(20.0 * KmhToCmPerSec * Sec, 0.0, 0.0); });
	TestTrue(TEXT("Unter 30 km/h keine Vorhersage"), Predictor->PredictPath(NoRoads).IsEmpty());
	Predictor->Reset();
	Drive(*Predictor, 2.0, Straight);
	Predictor->Track(FVector(9.0e6, 0.0, 0.0), FrameSec);
	TestTrue(TEXT("Nach einem Ortswechsel beginnt die Vorhersage neu"), Predictor->PredictPath(NoRoads).IsEmpty() && Predictor->GetSpeedKmh() == 0.0);
	Predictor->Track(FVector(NAN, 0.0, 0.0), FrameSec);
	TestTrue(TEXT("Ungueltiger Ort zaehlt nicht"), Predictor->GetSpeedKmh() == 0.0);

	// Höchste Strecke im Flugzeug
	Drive(*Predictor, 2.0, [](double Sec) { return FVector(1000.0 * KmhToCmPerSec * Sec, 0.0, 0.0); });
	Path = Predictor->PredictPath(NoRoads);
	TestTrue(TEXT("Hoechstens 600 m voraus"), !Path.IsEmpty() && Path.Last().X - 2000.0 * KmhToCmPerSec <= Settings.MaxDistanceM * 100.0 + 1.0);

	const FSLMeasure Cost = FSLMeasure::TimeMs([Predictor, &NoRoads]()
	{
		for (int32 Index = 0; Index < 100; ++Index)
		{
			Predictor->PredictPath(NoRoads);
		}
	});
	Cost.Check(*this, TEXT("100 Vorhersagen"), TEXT("ms"), 100.0 * MaxCostMs);
	return true;
}

#if WITH_EDITOR

namespace SLStreamingTests
{
	USLPartitionAudit::FActorEntry MakeEntry(const TCHAR* Name, const FVector& CenterM, double SizeM, const TCHAR* Grid)
	{
		USLPartitionAudit::FActorEntry Entry;
		Entry.Name = Name;
		Entry.Id = FGuid::NewGuid();
		Entry.Bounds = FBox::BuildAABB(CenterM * 100.0, FVector(SizeM * 50.0));
		Entry.Grid = Grid;
		return Entry;
	}

	int32 CountClass(TConstArrayView<USLPartitionAudit::FActorEntry> Actors, const UClass& Class)
	{
		int32 Count = 0;
		for (const USLPartitionAudit::FActorEntry& Actor : Actors)
		{
			Count += Actor.Class != nullptr && Actor.Class->IsChildOf(&Class) ? 1 : 0;
		}
		return Count;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingRulesTest,
	"SL.World.010.Rules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLStreamingRulesTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;
	using EFinding = USLPartitionAudit::EFinding;

	const USLStreamingSettings& Settings = *GetDefault<USLStreamingSettings>();

	// Raster nach Modul 010
	const int32 CellsM[] = { 256, 128, 64, 32 };
	const int32 RangesM[] = { 1500, 600, 250, 60 };
	if (!TestEqual(TEXT("Zahl der Raster"), Settings.Grids.Num(), static_cast<int32>(UE_ARRAY_COUNT(CellsM))))
	{
		return false;
	}
	for (int32 Index = 0; Index < Settings.Grids.Num(); ++Index)
	{
		TestEqual(FString::Printf(TEXT("%s: Zelle in m"), *Settings.Grids[Index].Name.ToString()), Settings.Grids[Index].CellSizeCm / 100, CellsM[Index]);
		TestEqual(FString::Printf(TEXT("%s: Ladeentfernung in m"), *Settings.Grids[Index].Name.ToString()), Settings.Grids[Index].LoadingRangeCm / 100, RangesM[Index]);
	}
	TestTrue(TEXT("Letztes Fernmodell reicht 12 km weit"), Settings.DistanceModels.Last().LoadingRangeCm >= 1200000);
	TestTrue(TEXT("Laterne im kleinen Raster"), Settings.FindGridForSize(800.0).Name == Settings.Grids[2].Name);
	TestTrue(TEXT("Haus im mittleren Raster"), Settings.FindGridForSize(2000.0).Name == Settings.Grids[1].Name);
	TestTrue(TEXT("Strassenblock im grossen Raster"), Settings.FindGridForSize(12000.0).Name == Settings.Grids[0].Name);

	// Zellen: zwei Nachbarn, ein Haus über der Grenze und eins, das deutlich darüber hinausragt
	const auto CellOf = [](double X, double SizeM) { return USLPartitionAudit::FindCell(FBox::BuildAABB(FVector(X, 32.0, 0.0) * 100.0, FVector(SizeM * 50.0)), 6400); };
	TestTrue(TEXT("Zelle 0"), CellOf(32.0, 10.0) == FIntVector(0, 0, 0));
	TestTrue(TEXT("Zelle -1"), CellOf(-1.0, 10.0) == FIntVector(-1, 0, 0));
	TestTrue(TEXT("Etwas zu gross bleibt in seiner Zelle"), CellOf(32.0, 80.0) == FIntVector(0, 0, 0));
	TestTrue(TEXT("Viel zu gross kommt eine Ebene hoeher"), CellOf(32.0, 110.0) == FIntVector(0, 0, 1));

	// Fünf Fehler, die das Audit finden muss, zwischen lauter richtigen Actors
	TArray<USLPartitionAudit::FActorEntry> Actors;
	for (int32 Index = 0; Index < 20; ++Index)
	{
		Actors.Add(MakeEntry(TEXT("Haus"), FVector(Index * 100.0 + 50.0, 50.0, 10.0), 20.0, TEXT("Medium")));
		// Alle teilen sich dasselbe Mesh, es zählt je Zelle nur einmal.
		Actors.Last().AssetsMB.Add(TEXT("Mesh"), 50.0);
	}
	TestEqual(TEXT("Funde ohne Fehler"), USLPartitionAudit::Check(Actors, Settings).Findings.Num(), 0);

	Actors[3].AssetsMB.Add(TEXT("Statue"), 20.0);
	Actors.Add(MakeEntry(TEXT("Halle"), FVector(50.0, 500.0, 0.0), 60.0, TEXT("Small")));
	Actors.Add(MakeEntry(TEXT("Tippfehler"), FVector(50.0, 700.0, 0.0), 5.0, TEXT("Smal")));
	Actors.Add(MakeEntry(TEXT("Vergessen"), FVector(50.0, 900.0, 0.0), 5.0, TEXT("")));
	Actors.Add(MakeEntry(TEXT("Gelaende"), FVector(50.0, 900.0, 0.0), 200.0, TEXT("")));
	Actors.Last().Class = ALandscapeStreamingProxy::StaticClass();
	Actors.Add(MakeEntry(TEXT("Wald"), FVector(300.0, 900.0, 0.0), 256.0, TEXT("")));
	Actors.Last().Class = APCGPartitionActor::StaticClass();
	Actors.Add(MakeEntry(TEXT("Insel"), FVector(7600.0, 0.0, 0.0), 5.0, TEXT("Small")));
	Actors.Add(MakeEntry(TEXT("Himmel"), FVector::ZeroVector, 5.0, TEXT("")));
	Actors.Last().bIsSpatiallyLoaded = false;
	Actors[0].References = { Actors[19].Id, Actors.Last().Id };
	Actors[5].References = { Actors[5].Id };
	const USLPartitionAudit::FReport Report = USLPartitionAudit::Check(Actors, Settings);
	TestEqual(TEXT("Zu schwere Zellen"), Report.CountFindings(EFinding::HeavyCell), 1);
	TestEqual(TEXT("Falsche Raster"), Report.CountFindings(EFinding::WrongGrid), 2);
	TestEqual(TEXT("Ohne Raster"), Report.CountFindings(EFinding::NoGrid), 1);
	TestEqual(TEXT("Verweise ueber Zellgrenzen"), Report.CountFindings(EFinding::CrossReference), 1);
	TestEqual(TEXT("Ausserhalb der Welt"), Report.CountFindings(EFinding::OutsideWorld), 1);
	TestTrue(TEXT("Schwerste Zelle steht vorn"), !Report.Cells.IsEmpty() && FMath::IsNearlyEqual(Report.Cells[0].SizeMB, 70.0));

	FString FileName;
	TestTrue(TEXT("Bericht geschrieben"), USLPartitionAudit::WriteReport(Report, TEXT("Regeltest"), FileName) && IFileManager::Get().FileExists(*FileName));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingCellSizeTest,
	"SL.World.010.CellSize",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLStreamingCellSizeTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	const USLStreamingSettings* const Settings = FSLPartitionAssets::LoadSettings();
	if (Settings == nullptr)
	{
		AddError(TEXT("DA_StreamingSettings fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("CellSize"));
	for (const TCHAR* const MapPackage : { USLMapTool::WorldPackageName, FSLTrackMapTool::MapPackageName })
	{
		const FString Name = FPackageName::GetShortName(MapPackage);
		if (!FPackageName::DoesPackageExist(MapPackage))
		{
			AddError(FString::Printf(TEXT("%s fehlt. Editor schliessen und Tools/CreateMap.ps1 ausfuehren"), *Name));
			continue;
		}
		UWorld* const World = UEditorLoadingAndSavingUtils::LoadMap(FPackageName::LongPackageNameToFilename(MapPackage, FPackageName::GetMapPackageExtension()));
		TArray<USLPartitionAudit::FActorEntry> Actors;
		FString Problem;
		if (!TestNotNull(*(Name + TEXT(" wurde geladen")), World) || !USLPartitionAudit::CollectActors(*World, Actors, Problem))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Name, *Problem));
			continue;
		}
		for (const FString& Text : FSLPartitionSetup::FindProblems(*World, *Settings))
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Name, *Text));
		}

		const USLPartitionAudit::FReport Report = USLPartitionAudit::Check(Actors, *Settings);
		FString FileName;
		TestTrue(TEXT("Bericht geschrieben"), USLPartitionAudit::WriteReport(Report, Name, FileName));
		for (const USLPartitionAudit::FFinding& Finding : Report.Findings)
		{
			AddError(FString::Printf(TEXT("%s: %s"), *Name, *Finding.Text));
		}
		AddInfo(FString::Printf(TEXT("%s: %d Actors in %d Zellen"), *Name, Report.ActorCount, Report.Cells.Num()));
		// Null MB hieße, dass die Prüfung keine Actors gesehen hat.
		Log.AddRange(Name + TEXT(": schwerste Zelle"), Report.Cells.IsEmpty() ? 0.0 : Report.Cells[0].SizeMB, TEXT("MB"), 0.01, Settings->MaxCellMB);

		if (FCString::Strcmp(MapPackage, USLMapTool::WorldPackageName) == 0)
		{
			// Alles aus L_M1 muss auch hier stehen. Mehr ist erlaubt, denn die Karte wächst.
			TestTrue(TEXT("Alle Gebaeude aus L_M1"), CountClass(Actors, *ASLBuilding::StaticClass()) >= USLBlockTool::BuildingCount);
			TestTrue(TEXT("Strasse"), CountClass(Actors, *ASLStreetBlock::StaticClass()) >= 1);
			TestTrue(TEXT("Gelaende in Stuecken"), CountClass(Actors, *ALandscapeStreamingProxy::StaticClass()) >= 1);
			TestEqual(TEXT("BP_SkyRig"), CountClass(Actors, *ASLSkyRig::StaticClass()), 1);
			TestEqual(TEXT("PostProcessBase"), CountClass(Actors, *ASLPostProcessBase::StaticClass()), 1);
			TestTrue(TEXT("PlayerStart"), CountClass(Actors, *APlayerStart::StaticClass()) >= 1);
		}
	}
	return !HasAnyErrors();
}

#endif

#if CSV_PROFILER

namespace SLStreamingTests
{
	void StartDrive(FAutomationTestBase& Test, FSLStreamingDrive::FPlan&& Plan)
	{
		const TSharedRef<FSLStreamingDrive> Run = MakeShared<FSLStreamingDrive>(Test, MoveTemp(Plan));
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Run]() { return Run->Update(); }));
	}

}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingDriveTest, "SL.World.010.Drive250",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLStreamingDriveTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double SpeedKmh = 250.0;

	FSLStreamingDrive::FPlan Plan;
	Plan.DurationSec = FSLTrackMapTool::LengthCm / (SpeedKmh * KmhToCmPerSec);
	Plan.GetLocation = [DurationSec = Plan.DurationSec](double Sec) { return FSLTrackMapTool::GetLocation(Sec / DurationSec); };
	Plan.OnFinished = [this](const FSLStreamingDrive::FResult& Result)
	{
		FSLMeasureLog Log(*this, MeasureFolder, TEXT("Drive250"));
		Log.AddRange(TEXT("Bilder mit fehlenden Zellen"), Result.MissingFrameCount, TEXT("Bilder"), 0.0, 0.0);
		Log.AddRange(TEXT("Stopps ueber 5 ms"), Result.StopCount, TEXT("Stopps"), 0.0, 0.0);
		// Null hieße, dass die Engine die Zeit nicht gemessen hat.
		Log.AddRange(TEXT("Nachladen auf dem Game Thread"), Result.StreamingMs, TEXT("ms"), 0.001, 0.90);
	};
	StartDrive(*this, MoveTemp(Plan));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingPreloadTest, "SL.World.010.Preload",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLStreamingPreloadTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double RadiusCm = 30000.0;
	constexpr double MaxWaitSec = 6.0;

	struct FState
	{
		double StartSec = 0.0;
		double ReadySec = 0.0;
		int32 CellCount = 0;
		bool bWasEmpty = false;
	};
	const TSharedRef<FState> State = MakeShared<FState>();

	FSLStreamingDrive::FPlan Plan;
	Plan.DurationSec = 2.0 * MaxWaitSec;
	Plan.GetLocation = [](double) { return FSLTrackMapTool::GetLocation(0.0); };
	Plan.OnFrame = [State](UWorld& World)
	{
		// 8 km weiter, dort ist noch nichts geladen.
		const FVector Target = FSLTrackMapTool::GetLocation(0.8);
		USLStreamingSubsystem& Streaming = *World.GetSubsystem<USLStreamingSubsystem>();
		const double Now = FPlatformTime::Seconds();
		if (State->StartSec == 0.0)
		{
			State->StartSec = Now;
			State->bWasEmpty = Streaming.CountCells(Target, RadiusCm).Loaded == 0;
			Streaming.RequestPreload(Target, static_cast<float>(RadiusCm));
		}
		else if (State->ReadySec == 0.0 && Streaming.IsReady(Target))
		{
			State->ReadySec = Now - State->StartSec;
			const FSLCellCount Count = Streaming.CountCells(Target, RadiusCm);
			State->CellCount = Count.GetMissing() == 0 ? Count.Total : 0;
		}
	};
	Plan.OnFinished = [this, State](const FSLStreamingDrive::FResult& Result)
	{
		AddInfo(FString::Printf(TEXT("300 m Umkreis in 8 km Entfernung: %d Zellen in %.2f s"), State->CellCount, State->ReadySec));
		TestTrue(TEXT("Vorher war dort nichts geladen"), State->bWasEmpty);
		FSLMeasureLog(*this, MeasureFolder, TEXT("Preload")).AddRange(TEXT("Vorladen mit 300 m Umkreis"), State->ReadySec, TEXT("s"), 0.001, MaxWaitSec);
		TestTrue(TEXT("Alle Zellen sind da"), State->CellCount > 0);
	};
	StartDrive(*this, MoveTemp(Plan));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingMemoryCapTest, "SL.World.010.MemoryCap",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLStreamingMemoryCapTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double DurationSec = 1800.0;
	constexpr double MinSpeedKmh = 30.0;
	constexpr double MaxSpeedKmh = 250.0;
	constexpr double MinLegSec = 10.0;
	constexpr double MaxLegSec = 60.0;

	// Abschnitte mit zufälligem Tempo und Richtung. An den Enden der Strecke geht es zurück.
	struct FLeg
	{
		double StartSec = 0.0;
		double StartShare01 = 0.0;
		double SharePerSec = 0.0;
	};
	TArray<FLeg> Legs;
	FRandomStream Random(10);
	double Share01 = 0.5;
	for (double Sec = 0.0; Sec < DurationSec;)
	{
		const double SpeedShare = Random.FRandRange(MinSpeedKmh, MaxSpeedKmh) * KmhToCmPerSec / FSLTrackMapTool::LengthCm;
		double Direction = Random.FRand() < 0.5f ? -1.0 : 1.0;
		const double LegSec = Random.FRandRange(MinLegSec, MaxLegSec);
		Direction = FMath::IsWithin(Share01 + Direction * SpeedShare * LegSec, 0.0, 1.0) ? Direction : -Direction;
		Legs.Add({ Sec, Share01, Direction * SpeedShare });
		Share01 = FMath::Clamp(Share01 + Direction * SpeedShare * LegSec, 0.0, 1.0);
		Sec += LegSec;
	}

	FSLStreamingDrive::FPlan Plan;
	Plan.DurationSec = DurationSec;
	Plan.bMeasureEmpty = true;
	Plan.GetLocation = [Route = MoveTemp(Legs)](double AtSec)
	{
		const int32 Index = FMath::Max(0, Algo::UpperBoundBy(Route, AtSec, &FLeg::StartSec) - 1);
		return FSLTrackMapTool::GetLocation(FMath::Clamp(Route[Index].StartShare01 + Route[Index].SharePerSec * (AtSec - Route[Index].StartSec), 0.0, 1.0));
	};
	Plan.OnFinished = [this](const FSLStreamingDrive::FResult& Result)
	{
		const USLStreamingSettings& Settings = *GetDefault<USLStreamingSettings>();
		FSLMeasureLog Log(*this, MeasureFolder, TEXT("MemoryCap"));
		Log.AddRange(TEXT("Arbeitsspeicher der Zellen"), Result.MaxMB - Result.EmptyMB, TEXT("MB"), 0.01, Settings.MaxCellsRamMB);
		Log.AddRange(TEXT("Grafikspeicher der Zellen"), Result.MaxVideoMB, TEXT("MB"), 0.0, Settings.MaxCellsVramMB);
		Log.AddRange(TEXT("Bilder mit fehlenden Zellen"), Result.MissingFrameCount, TEXT("Bilder"), 0.0, 0.0);
	};
	StartDrive(*this, MoveTemp(Plan));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingUnloadAllTest, "SL.World.010.UnloadAll",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLStreamingUnloadAllTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double RoundSec = 90.0;
	constexpr double MaxDeviation01 = 0.03;

	FSLStreamingDrive::FPlan Plan;
	Plan.DurationSec = RoundSec;
	Plan.GetLocation = [](double Sec)
	{
		// Kreis von 2 km Durchmesser. Nach Süden liegt nichts, dort leert sich der Speicher ganz.
		const double Angle = 2.0 * UE_DOUBLE_PI * Sec / RoundSec;
		return FSLTrackMapTool::GetLocation(0.5) + FVector(FMath::Sin(Angle), 1.0 - FMath::Cos(Angle), 0.0) * 100000.0;
	};
	Plan.OnFinished = [this](const FSLStreamingDrive::FResult& Result)
	{
		FSLMeasureLog Log(*this, MeasureFolder, TEXT("UnloadAll"));
		Log.AddTarget(TEXT("Speicher nach der Runde"), Result.EndMB, TEXT("MB"), Result.StartMB, MaxDeviation01);
	};
	StartDrive(*this, MoveTemp(Plan));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLStreamingHlodSwapTest, "SL.World.010.HlodSwap",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLStreamingHlodSwapTest::RunTest(const FString& Parameters)
{
	using namespace SLStreamingTests;

	constexpr double DurationSec = 60.0;
	constexpr double SpeedKmh = 250.0;

	const TSharedRef<FSLHlodSwapWatch> Watch = MakeShared<FSLHlodSwapWatch>();
	const auto GetLocation = [](double Sec) { return FSLTrackMapTool::GetLocation(0.3 + Sec * SpeedKmh * KmhToCmPerSec / FSLTrackMapTool::LengthCm); };
	const TSharedRef<double> StartSec = MakeShared<double>(0.0);

	FSLStreamingDrive::FPlan Plan;
	Plan.DurationSec = DurationSec;
	Plan.GetLocation = GetLocation;
	Plan.OnFrame = [Watch, StartSec, GetLocation](UWorld& World)
	{
		const double Now = FPlatformTime::Seconds();
		*StartSec = *StartSec == 0.0 ? Now : *StartSec;
		Watch->Update(World, GetLocation(Now - *StartSec));
	};
	Plan.OnFinished = [this, Watch](const FSLStreamingDrive::FResult& Result)
	{
		if (Watch->GetCellCount() == 0)
		{
			AddError(TEXT("L_Test_010 hat keine Fernmodelle. Editor schliessen und Tools/BuildHlods.ps1 ausfuehren"));
			return;
		}
		AddInfo(FString::Printf(TEXT("%d Zellen mit Fernmodell, %d Wechsel, laengste Luecke %d Bilder"), Watch->GetCellCount(), Watch->GetSwapCount(), Watch->GetLongestGap()));
		TestTrue(TEXT("Wechsel gesehen"), Watch->GetSwapCount() > 0);
		FSLMeasureLog(*this, MeasureFolder, TEXT("HlodSwap")).AddRange(TEXT("Laengste Luecke"), Watch->GetLongestGap(), TEXT("Bilder"), 0.0, 1.0);
	};
	StartDrive(*this, MoveTemp(Plan));
	return true;
}

#endif

#endif
