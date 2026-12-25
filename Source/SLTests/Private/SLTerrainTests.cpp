// Tests für Modul 009 (Terrain). Start über Tools/Test.ps1 -Filter SL.World.009

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/BoxComponent.h"
#include "Data/SLSurfaceTable.h"
#include "Engine/CollisionProfile.h"
#include "Engine/World.h"
#include "FileHelpers.h"
#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "SLHeightmapTool.h"
#include "SLServices.h"
#include "SLSurfaceSubsystem.h"
#include "SLSurfaceTypes.h"
#include "SLTerrainMaps.h"
#include "SLTestGame.h"

#include <limits>

namespace SLTerrainTests
{
	/** Kantenlänge einer Testplatte. Darauf haben 10 Punkte je in einer eigenen Zelle Platz. */
	constexpr double PlateSizeCm = 1000.0;
	constexpr double PlateHalfHeightCm = 50.0;
	constexpr int32 PointsPerPlate = 10;
	constexpr int32 PointCount = PointsPerPlate * FSLSurfaceTypes::Count;

	/** Oberkante aller Platten. */
	constexpr double GroundZCm = 0.0;

	/** Kleines Spiel mit einer Platte je Oberfläche, nebeneinander auf der X-Achse. */
	struct FPlateWorld
	{
		explicit FPlateWorld(FAutomationTestBase& Test);

		/** Punkt auf einer Platte, dicht über dem Boden wie bei einem Reifen. */
		static FVector GetPoint(int32 Plate, int32 Point);

		/** Lässt die Spielzeit vergehen, ohne die Welt zu ticken. */
		void AdvanceTime(double TimeSec) const { Game.GetWorld()->TimeSeconds += TimeSec; }

		bool IsReady() const { return Surfaces != nullptr && PlateCount == FSLSurfaceTypes::Count; }

		FSLTestGame Game;
		USLSurfaceSubsystem* Surfaces = nullptr;
		int32 PlateCount = 0;

	private:
		void AddPlate(int32 Plate, UPhysicalMaterial& Material) const;
	};

	FPlateWorld::FPlateWorld(FAutomationTestBase& Test)
	{
		Surfaces = Game.GetWorld()->GetSubsystem<USLSurfaceSubsystem>();
		Test.TestNotNull(TEXT("Oberflaechen-Abfrage"), Surfaces);

		for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
		{
			const FString PackageName = FString(TEXT("/Game/SL/World/009_Terrain/PM_")) + Type.Name;
			UPhysicalMaterial* const Material = FPackageName::DoesPackageExist(PackageName)
				? LoadObject<UPhysicalMaterial>(nullptr, *(PackageName + TEXT(".PM_") + Type.Name))
				: nullptr;
			if (Material == nullptr)
			{
				Test.AddError(FString::Printf(TEXT("%s fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), *PackageName));
				continue;
			}
			AddPlate(PlateCount, *Material);
			++PlateCount;
		}
	}

	void FPlateWorld::AddPlate(int32 Plate, UPhysicalMaterial& Material) const
	{
		AActor* const Actor = Game.GetWorld()->SpawnActor<AActor>();
		UBoxComponent* const Box = NewObject<UBoxComponent>(Actor);
		Box->SetBoxExtent(FVector(PlateSizeCm / 2.0, PlateSizeCm / 2.0, PlateHalfHeightCm));
		Box->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		Box->SetPhysMaterialOverride(&Material);
		Box->SetWorldLocation(FVector((Plate + 0.5) * PlateSizeCm, 0.0, GroundZCm - PlateHalfHeightCm));
		Actor->SetRootComponent(Box);
		Box->RegisterComponent();
	}

	FVector FPlateWorld::GetPoint(int32 Plate, int32 Point)
	{
		const double Offset = (Point + 0.5) * PlateSizeCm / PointsPerPlate;
		return FVector(Plate * PlateSizeCm + Offset, Offset - PlateSizeCm / 2.0, GroundZCm + 2.0);
	}

	/** Meldet einen Fehler, wenn statt des Assets nur die leere Vorgabe gilt. */
	const USLSurfaceTable* GetSavedTable(FAutomationTestBase& Test, const FPlateWorld& Plates)
	{
		const USLSurfaceTable* const Table = Plates.Surfaces->GetTable();
		Test.TestFalse(TEXT("Es gilt nur die leere Vorgabe statt DA_SurfaceTable"), Table->HasAnyFlags(RF_ClassDefaultObject));
		return Table;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSurfaceTypeTest,
	"SL.World.009.SurfaceType",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLSurfaceTypeTest::RunTest(const FString& Parameters)
{
	using namespace SLTerrainTests;

	// Name, Tag und Nummer müssen im Code und in der ini zusammenpassen, sonst zeigt der Editor falsche Bezeichnungen.
	for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
	{
		TestEqual(TEXT("Tag zum Namen"), Type.Tag.ToString(), FString(TEXT("SL.Surface.")) + Type.Name);
		const bool bNamed = GetDefault<UPhysicsSettings>()->PhysicalSurfaces.ContainsByPredicate([&Type](const FPhysicalSurfaceName& Entry)
		{
			return Entry.Type == Type.Surface && Entry.Name == FName(Type.Name);
		});
		TestTrue(FString::Printf(TEXT("%s steht mit der richtigen Nummer in DefaultEngine.ini"), Type.Name), bNamed);
	}

	const FPlateWorld Plates(*this);
	if (!Plates.IsReady())
	{
		return false;
	}

	int32 CorrectCount = 0;
	for (int32 Plate = 0; Plate < FSLSurfaceTypes::Count; ++Plate)
	{
		for (int32 Point = 0; Point < PointsPerPlate; ++Point)
		{
			const FSLSurfaceState State = Plates.Surfaces->QuerySurface(FPlateWorld::GetPoint(Plate, Point));
			CorrectCount += State.Type == FSLSurfaceTypes::GetAll()[Plate].Tag ? 1 : 0;
			TestEqual(TEXT("Naesse ohne Wetter"), State.WetnessPct, 0.0f);
			TestEqual(TEXT("Wassertiefe ohne Wasser"), State.WaterDepthCm, 0.0f);
		}
	}
	TestEqual(TEXT("Richtige Tags"), CorrectCount, PointCount);
	AddInfo(FString::Printf(TEXT("%d von %d Tags richtig"), CorrectCount, PointCount));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFrictionValuesTest,
	"SL.World.009.FrictionValues",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFrictionValuesTest::RunTest(const FString& Parameters)
{
	using namespace SLTerrainTests;

	const FPlateWorld Plates(*this);
	if (!Plates.IsReady())
	{
		return false;
	}
	const USLSurfaceTable* const Table = GetSavedTable(*this, Plates);

	for (int32 Plate = 0; Plate < FSLSurfaceTypes::Count; ++Plate)
	{
		const FSLSurfaceType& Type = FSLSurfaceTypes::GetAll()[Plate];
		const FSLSurfaceRow* const Row = Table->FindRow(Type.Tag);
		if (!TestNotNull(*FString::Printf(TEXT("Zeile fuer %s"), Type.Name), Row))
		{
			continue;
		}
		const float Friction = Plates.Surfaces->QuerySurface(FPlateWorld::GetPoint(Plate, 0)).Friction;
		TestEqual(FString::Printf(TEXT("Reibwert von %s"), Type.Name), Friction, Row->FrictionFactor);
		AddInfo(FString::Printf(TEXT("%s: Reibwert %.2f"), Type.Name, Friction));
	}

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLQueryCostTest,
	"SL.World.009.QueryCost",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLQueryCostTest::RunTest(const FString& Parameters)
{
	using namespace SLTerrainTests;

	const FPlateWorld Plates(*this);
	if (!Plates.IsReady())
	{
		return false;
	}

	constexpr int32 QueriesPerFrame = 400;
	constexpr int32 PointsPerRow = 80;
	constexpr double MaxTracedMs = 1.2;
	constexpr double MaxCachedMs = 0.2;
	constexpr int32 MeasureRuns = 10;

	// 400 Orte im Abstand von 1 m, jeder in einer eigenen Zelle und verteilt auf alle Platten.
	TArray<FVector> Locations;
	for (int32 Index = 0; Index < QueriesPerFrame; ++Index)
	{
		Locations.Add(FVector((Index % PointsPerRow + 0.5) * 100.0, (Index / PointsPerRow - 2) * 100.0, GroundZCm + 2.0));
	}

	// Die Summe verhindert, dass der Compiler die Schleife entfernt, und zeigt Unterschiede zwischen beiden Wegen.
	const auto MeasureMs = [&Plates, &Locations](double& OutFrictionSum)
	{
		OutFrictionSum = 0.0;
		const double StartSec = FPlatformTime::Seconds();
		for (const FVector& Location : Locations)
		{
			OutFrictionSum += Plates.Surfaces->QuerySurface(Location).Friction;
		}
		return (FPlatformTime::Seconds() - StartSec) * 1000.0;
	};

	double TracedMs = 0.0;
	double CachedMs = 0.0;
	const double CacheTimeSec = Plates.Surfaces->GetTable()->CacheTimeSec;
	for (int32 Run = 0; Run < MeasureRuns; ++Run)
	{
		// Danach ist jeder gemerkte Wert abgelaufen, und alle 400 Strahlen laufen neu.
		Plates.AdvanceTime(CacheTimeSec * 2.0);
		double TracedSum = 0.0;
		double CachedSum = 0.0;
		TracedMs += MeasureMs(TracedSum) / MeasureRuns;
		CachedMs += MeasureMs(CachedSum) / MeasureRuns;
		TestEqual(TEXT("Zwischenspeicher liefert dieselben Werte"), CachedSum, TracedSum);
	}

	TestTrue(FString::Printf(TEXT("400 Abfragen ohne Zwischenspeicher: %.3f ms, erlaubt sind %.1f ms"), TracedMs, MaxTracedMs), TracedMs <= MaxTracedMs);
	TestTrue(FString::Printf(TEXT("400 Abfragen mit Zwischenspeicher: %.3f ms, erlaubt sind %.1f ms"), CachedMs, MaxCachedMs), CachedMs <= MaxCachedMs);
	AddInfo(FString::Printf(TEXT("Ohne Zwischenspeicher %.3f ms, mit %.3f ms, Mittel aus %d Laeufen"), TracedMs, CachedMs, MeasureRuns));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLHeightMatchTest,
	"SL.World.009.HeightMatch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLHeightMatchTest::RunTest(const FString& Parameters)
{
	constexpr int32 MeasurePoints = 100;

	// Erst die Quelldateien: Bauzone eben, Hügel nicht zu hoch, alle Oberflächen vorhanden.
	FSLTerrainMaps Maps;
	FString Problem;
	if (!USLHeightmapTool::LoadPrototypeMaps(Maps, Problem))
	{
		AddError(Problem);
		return false;
	}
	for (const FString& MapProblem : Maps.FindProblems(FSLTerrainSpec()))
	{
		AddError(MapProblem);
	}

	const FString MapPackage = TEXT("/Game/SL/World/L_M1");
	if (!FPackageName::DoesPackageExist(MapPackage))
	{
		AddError(TEXT("L_M1 fehlt. Im Editor: File > New Level > Open World, speichern als /Game/SL/World/L_M1"));
		return false;
	}
	UWorld* const World = UEditorLoadingAndSavingUtils::LoadMap(
		FPackageName::LongPackageNameToFilename(MapPackage, FPackageName::GetMapPackageExtension()));
	if (!TestNotNull(TEXT("L_M1 wurde geladen"), World))
	{
		return false;
	}

	double MaxErrorCm = 0.0;
	if (!USLHeightmapTool::MeasureHeightError(*World, MeasurePoints, MaxErrorCm, Problem))
	{
		AddError(Problem);
		return false;
	}
	TestTrue(
		FString::Printf(TEXT("Bild und Kollision weichen %.2f cm ab, erlaubt sind %.1f cm"), MaxErrorCm, USLHeightmapTool::MaxHeightErrorCm),
		MaxErrorCm <= USLHeightmapTool::MaxHeightErrorCm);
	AddInfo(FString::Printf(TEXT("Groesste Abweichung an %d Punkten: %.3f cm"), MeasurePoints, MaxErrorCm));

	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLOutsideWorldTest,
	"SL.World.009.OutsideWorld",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLOutsideWorldTest::RunTest(const FString& Parameters)
{
	using namespace SLTerrainTests;

	const FPlateWorld Plates(*this);
	if (!Plates.IsReady())
	{
		return false;
	}

	const double Infinity = std::numeric_limits<double>::infinity();
	const struct
	{
		const TCHAR* Name;
		FVector Location;
	}
	Places[] =
	{
		{ TEXT("neben der Karte"), FVector(0.0, 100000.0, 0.0) },
		{ TEXT("weit ueber dem Boden"), FVector(500.0, 0.0, 100000.0) },
		{ TEXT("unter der Karte"), FVector(500.0, 0.0, -100000.0) },
		{ TEXT("am Rand des Zahlenbereichs"), FVector(1.0e30, -1.0e30, 0.0) },
		{ TEXT("unendlich weit weg"), FVector(Infinity, 0.0, 0.0) },
		{ TEXT("an einem ungueltigen Ort"), FVector(std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0) }
	};
	for (const auto& Place : Places)
	{
		const FSLSurfaceState State = Plates.Surfaces->QuerySurface(Place.Location);
		TestFalse(FString::Printf(TEXT("Kein Typ %s"), Place.Name), State.Type.IsValid());
		TestEqual(FString::Printf(TEXT("Reibwert %s"), Place.Name), State.Friction, 1.0f);
	}

	// Andere Module fragen über das Dienst-Verzeichnis und müssen dieselbe Antwort bekommen.
	Plates.Surfaces->OnWorldBeginPlay(*Plates.Game.GetWorld());
	const USLServices* const Services = USLServices::Get(Plates.Game.GetWorld());
	TestTrue(TEXT("ISLSurfaceQuery hat einen Anbieter"), Services->HasProvider<ISLSurfaceQuery>());
	TestFalse(TEXT("Kein Typ ueber den Dienst"), Services->Find<ISLSurfaceQuery>()->QuerySurface(Places[0].Location).Type.IsValid());

	return !HasAnyErrors();
}

#endif
