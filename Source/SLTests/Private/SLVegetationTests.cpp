// Tests für Modul 015 (Vegetation) ohne Grafikkarte: Dichte, freie Straßen, Wind, Gras und Aufprall.
//
// Im Editor: Tools/Test.ps1 -Filter SL.World.015

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR

#include "Components/CapsuleComponent.h"
#include "Elements/PCGStaticMeshSpawner.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceConstant.h"
#include "MeshSelectors/PCGMeshSelectorByAttribute.h"
#include "PCGGraph.h"
#include "PCGNode.h"
#include "SLBuildingTypes.h"
#include "SLBushComponent.h"
#include "SLEventBus.h"
#include "SLFoliageInteractionSubsystem.h"
#include "SLGameplayTags.h"
#include "SLHeightmapTool.h"
#include "SLJunctionShape.h"
#include "SLMaterialParameterSubsystem.h"
#include "SLMaterialParams.h"
#include "SLMeasureLog.h"
#include "SLMeshShape.h"
#include "SLPlantClearings.h"
#include "SLPlantScatter.h"
#include "SLPlantScatterSettings.h"
#include "SLPlantShapes.h"
#include "SLPlantShapeTable.h"
#include "SLPlantSite.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadPlan.h"
#include "SLRoadSettings.h"
#include "SLRoadTerrain.h"
#include "SLRoadTestNet.h"
#include "SLRoadTool.h"
#include "SLSurfaceTypes.h"
#include "SLTerrainMaps.h"
#include "SLTestEditorWorld.h"
#include "SLTestGame.h"
#include "SLTestListener.h"
#include "SLTree.h"
#include "SLVegetationAssets.h"
#include "SLVegetationDef.h"
#include "SLVegetationSettings.h"
#include "SLVehicle.h"
#include "SLVehicleTestRig.h"
#include "SLWind.h"
#include "UObject/StrongObjectPtr.h"

namespace SLVegetationTests
{
	const TCHAR* const MeasureFolder = TEXT("015_Vegetation");

	/** Obere Grenze in den Messwerten, wo nur die untere zählt. */
	constexpr double NoLimit = 1000000.0;

	/** Kante eines Quadrats von einem Hektar. */
	constexpr double HectareEdgeCm = 10000.0;

	const USLVegetationSettings* LoadSettings(FAutomationTestBase& Test)
	{
		const USLVegetationSettings* const Settings = FSLVegetationAssets::LoadSettings();
		if (Settings == nullptr)
		{
			Test.AddError(TEXT("DA_VegetationSettings fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		}
		return Settings;
	}

	/** Ebener, bewachsener Boden 10 m über dem Meer. */
	bool GetFlatGround(const FVector2D& Place, FSLPlantGround& OutGround)
	{
		OutGround = FSLPlantGround();
		OutGround.HeightCm = 1000.0;
		return true;
	}

	/** Gelände von L_Veyara, wie es CreateMap anlegt. */
	struct FVeyaraGround
	{
		bool Load(const FSLRoadTestNet& Net, FString& OutProblem)
		{
			if (!USLHeightmapTool::LoadWorldMaps(Maps, OutProblem))
			{
				return false;
			}
			Spec = USLHeightmapTool::GetWorldSpec();
			FSLRoadTerrain::FitMaps(Maps, Spec, Net.Roads, Net.Junctions, USLRoadGraphSubsystem::LoadSettings());
			for (const FSLSurfaceType& Type : FSLSurfaceTypes::GetAll())
			{
				const bool bSand = Type.Tag == SLTags::Surface_Sand;
				bIsSand.Add(bSand);
				bIsSoil.Add(bSand || Type.Tag == SLTags::Surface_Grass || Type.Tag == SLTags::Surface_Dirt || Type.Tag == SLTags::Surface_Mud);
			}
			return true;
		}

		double GetHalfSizeCm() const { return (Spec.GetVertexCount() - 1) / 2.0 * Spec.SpacingCm; }

		bool Read(const FVector2D& Place, FSLPlantGround& OutGround) const
		{
			const int32 Count = Spec.GetVertexCount();
			const FVector2D At = (Place + FVector2D(GetHalfSizeCm(), GetHalfSizeCm())) / Spec.SpacingCm;
			const int32 Column = FMath::FloorToInt32(At.X);
			const int32 Row = FMath::FloorToInt32(At.Y);
			if (Column < 0 || Row < 0 || Column >= Count - 1 || Row >= Count - 1)
			{
				return false;
			}
			const int32 Index = Row * Count + Column;
			const double Here = Spec.GetHeightCm(Maps.Heights[Index]);
			const double SlopeX = (Spec.GetHeightCm(Maps.Heights[Index + 1]) - Here) / Spec.SpacingCm;
			const double SlopeY = (Spec.GetHeightCm(Maps.Heights[Index + Count]) - Here) / Spec.SpacingCm;
			OutGround.HeightCm = Here + (SlopeX * (At.X - Column) + SlopeY * (At.Y - Row)) * Spec.SpacingCm;
			OutGround.Normal = FVector(-SlopeX, -SlopeY, 1.0).GetSafeNormal();
			OutGround.Soil01 = bIsSoil[Maps.Surfaces[Index]] ? 1.0 : 0.0;
			OutGround.Sand01 = bIsSand[Maps.Surfaces[Index]] ? 1.0 : 0.0;
			return true;
		}

		FSLTerrainMaps Maps;
		FSLTerrainSpec Spec;
		TArray<bool> bIsSoil;
		TArray<bool> bIsSand;
	};

	/** Fahrbahnen und Gehwege, unabhängig vom Spurnetz: aus Mittellinie und Querprofil jeder Straße und dem Umriss jeder Kreuzung. */
	class FPavement
	{
	public:
		explicit FPavement(const FSLRoadTestNet& Net)
		{
			for (int32 Index = 0; Index < Net.Roads.Num(); ++Index)
			{
				const FSLRoadRecord& Road = Net.Roads[Index];
				const double LeftCm = Road.Profile.GetHalfWidthCm() + USLRoadMeshBuilder::GetEdgeWidthCm(Road.LeftEdge);
				const double RightCm = Road.Profile.GetHalfWidthCm() + USLRoadMeshBuilder::GetEdgeWidthCm(Road.RightEdge);
				const TArray<FSLRoadPath::FRow>& Rows = Net.Paths[Index].Rows;
				for (int32 Row = 1; Row < Rows.Num(); ++Row)
				{
					AddPiece({ FVector2D(Rows[Row - 1].Position), FVector2D(Rows[Row].Position), LeftCm, RightCm });
				}
			}
			for (const FSLJunctionRecord& Junction : Net.Junctions)
			{
				FSLJunctionShape Shape;
				FString Problem;
				TArray<FVector2D> Outline;
				for (int32 Arm = 0; Shape.Make(Junction, Net.Rules, Problem) && Arm < Junction.Arms.Num(); ++Arm)
				{
					for (const FVector& Place : Shape.GetCorner(Arm))
					{
						Outline.Add(FVector2D(Place));
					}
				}
				Junctions.Add(MoveTemp(Outline));
			}
		}

		/** Abstand vom Rand der nächsten Straße, negativ auf der Straße. Höchstens ReachCm. */
		double GetGapCm(const FVector2D& Place) const
		{
			double GapCm = ReachCm;
			const FIntPoint Cell = GetCell(Place);
			for (int32 Y = Cell.Y - 1; Y <= Cell.Y + 1; ++Y)
			{
				for (int32 X = Cell.X - 1; X <= Cell.X + 1; ++X)
				{
					const TArray<FPiece>* const Pieces = Cells.Find(FIntPoint(X, Y));
					for (int32 Index = 0; Pieces != nullptr && Index < Pieces->Num(); ++Index)
					{
						GapCm = FMath::Min(GapCm, (*Pieces)[Index].GetGapCm(Place));
					}
				}
			}
			for (const TArray<FVector2D>& Outline : Junctions)
			{
				if (IsInside(Outline, Place))
				{
					return -1.0;
				}
			}
			return GapCm;
		}

		static constexpr double ReachCm = 1500.0;

	private:
		struct FPiece
		{
			FVector2D Start;
			FVector2D End;
			double LeftCm;
			double RightCm;

			double GetGapCm(const FVector2D& Place) const
			{
				const FVector2D Way = End - Start;
				const double Along01 = FMath::Clamp(((Place - Start) | Way) / Way.SizeSquared(), 0.0, 1.0);
				const FVector2D Offset = Place - (Start + Way * Along01);
				// Kreuzprodukt: positiv heißt rechts der Linie, denn +Y zeigt nach Süden.
				return Offset.Size() - ((Way ^ Offset) > 0.0 ? RightCm : LeftCm);
			}
		};

		static constexpr double CellCm = 4000.0;

		static FIntPoint GetCell(const FVector2D& Place) { return FIntPoint(FMath::FloorToInt32(Place.X / CellCm), FMath::FloorToInt32(Place.Y / CellCm)); }

		void AddPiece(const FPiece& Piece) { Cells.FindOrAdd(GetCell((Piece.Start + Piece.End) / 2.0)).Add(Piece); }

		/** Zählt die Kanten auf einem Strahl nach Osten. */
		static bool IsInside(const TArray<FVector2D>& Outline, const FVector2D& Place)
		{
			bool bInside = false;
			for (int32 Index = 0; Index < Outline.Num(); ++Index)
			{
				const FVector2D& A = Outline[Index];
				const FVector2D& B = Outline[(Index + 1) % Outline.Num()];
				if ((A.Y > Place.Y) != (B.Y > Place.Y) && Place.X < A.X + (Place.Y - A.Y) / (B.Y - A.Y) * (B.X - A.X))
				{
					bInside = !bInside;
				}
			}
			return bInside;
		}

		TMap<FIntPoint, TArray<FPiece>> Cells;
		TArray<TArray<FVector2D>> Junctions;
	};

	/** Fährt mit diesem Tempo los und liefert das kleinste danach, bis das Auto Seconds lang unterwegs war. */
	struct FCrashRun
	{
		double BeforeKmh = 0.0;
		double AfterKmh = 0.0;
		double DistanceM = 0.0;
	};

	/** Beschleunigt bis Kmh, hält das Tempo bis kurz vor den Baum und rollt dann ohne Gas. */
	FCrashRun DriveAgainst(FSLVehicleTestRig& Rig, const ASLVehicle& Vehicle, double Kmh, double TreeM)
	{
		constexpr double CoastM = 6.0;
		constexpr int32 MaxFrameCount = 3600;
		constexpr double AfterSec = 1.0;
		for (int32 Frame = 0; Frame < MaxFrameCount && Vehicle.GetActorLocation().X < (TreeM - CoastM) * 100.0; ++Frame)
		{
			FSLVehicleTestRig::Drive(Vehicle, FMath::Clamp((Kmh - FSLVehicleTestRig::GetSpeedKmh(Vehicle)) * 0.2, 0.0, 1.0));
			Rig.Tick();
		}
		FSLVehicleTestRig::Drive(Vehicle, 0.0);
		FCrashRun Run;
		Run.BeforeKmh = FSLVehicleTestRig::GetSpeedKmh(Vehicle);
		Rig.Run(AfterSec);
		Run.AfterKmh = FSLVehicleTestRig::GetSpeedKmh(Vehicle);
		Run.DistanceM = Vehicle.GetActorLocation().X / 100.0;
		return Run;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLVegetationDensityTest, "SL.World.015.Density", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVegetationDensityTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	constexpr double ForestPerHa = 600.0;
	const USLVegetationSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, MeasureFolder, TEXT("Density"));

	// Überall Wald, damit ein ganzer Hektar hineinpasst.
	FSLPlantRules Rules = Settings->MakeRules();
	Rules.ForestShare01 = 1.0;
	const FSLPlantScatter Forest(Settings->MakeSpecies(), Rules);
	const FSLPlantClearings Free;
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FVector2D Corner(Index * 3.3 * HectareEdgeCm, Index * -1.7 * HectareEdgeCm);
		const TArray<FSLPlantSpot> Trees = Forest.Scatter(FBox2D(Corner, Corner + FVector2D(HectareEdgeCm, HectareEdgeCm)), ESLPlantLayer::Tree, Free, &GetFlatGround);
		Log.AddTarget(FString::Printf(TEXT("Wald %d"), Index + 1), Trees.Num(), TEXT("Baeume/ha"), ForestPerHa, 0.05);

		double MinGapCm = MAX_dbl;
		for (int32 A = 0; A < Trees.Num(); ++A)
		{
			for (int32 B = A + 1; B < Trees.Num(); ++B)
			{
				MinGapCm = FMath::Min(MinGapCm, FVector::Dist2D(Trees[A].Location, Trees[B].Location));
			}
		}
		Log.AddRange(FString::Printf(TEXT("Wald %d: kleinster Abstand zweier Baeume"), Index + 1), MinGapCm, TEXT("cm"), 100.0, NoLimit);
	}

	// Vier Kartenstücke ergeben genau dasselbe wie ein großes.
	const FSLPlantScatter Real(Settings->MakeSpecies(), Settings->MakeRules());
	const FBox2D Whole(FVector2D(-7000.0, 2000.0), FVector2D(3000.0, 12000.0));
	const FVector2D Middle = Whole.GetCenter();
	const FBox2D Parts[] = { FBox2D(Whole.Min, Middle), FBox2D(FVector2D(Middle.X, Whole.Min.Y), FVector2D(Whole.Max.X, Middle.Y)),
		FBox2D(FVector2D(Whole.Min.X, Middle.Y), FVector2D(Middle.X, Whole.Max.Y)), FBox2D(Middle, Whole.Max) };
	for (const ESLPlantLayer Layer : { ESLPlantLayer::Tree, ESLPlantLayer::Bush, ESLPlantLayer::Grass, ESLPlantLayer::Cover })
	{
		TSet<FVector> Places;
		int32 PartCount = 0;
		for (const FBox2D& Part : Parts)
		{
			for (const FSLPlantSpot& Spot : Real.Scatter(Part, Layer, Free, &GetFlatGround))
			{
				Places.Add(Spot.Location);
				++PartCount;
			}
		}
		const TArray<FSLPlantSpot> All = Real.Scatter(Whole, Layer, Free, &GetFlatGround);
		int32 MissingCount = 0;
		for (const FSLPlantSpot& Spot : All)
		{
			MissingCount += Places.Contains(Spot.Location) ? 0 : 1;
		}
		const FString Name = FString::Printf(TEXT("Schicht %d"), static_cast<int32>(Layer));
		TestTrue(Name + TEXT(" waechst"), All.Num() > 0);
		TestEqual(Name + TEXT(": Pflanzen in vier Stuecken"), PartCount, All.Num());
		TestEqual(Name + TEXT(": fehlende Pflanzen"), MissingCount, 0);
	}

	// Straße: ein Baum je 12 m, an den Ecken freie Sicht.
	TArray<FSLPlantCurb> Curbs;
	FSLPlantSite::AddCurbs(FTransform::Identity, Curbs);
	const FBox2D Everywhere(FVector2D(-100000.0, -100000.0), FVector2D(100000.0, 100000.0));
	for (const FSLPlantCurb& Curb : Curbs)
	{
		const TArray<FSLPlantSpot> Row = Real.ScatterStreets(Everywhere, MakeArrayView(&Curb, 1));
		if (Row.Num() < 2)
		{
			AddError(TEXT("An der Strasse stehen keine Baeume"));
			continue;
		}
		for (int32 Index = 1; Index < Row.Num(); ++Index)
		{
			TestEqual(TEXT("Abstand zweier Strassenbaeume in cm"), FVector::Dist2D(Row[Index - 1].Location, Row[Index].Location), 1200.0, 1.0);
		}
		TestTrue(TEXT("Abstand zur Ecke"), FVector::Dist2D(Curb.Start, Row[0].Location) >= 1000.0 && FVector::Dist2D(Curb.End, Row.Last().Location) >= 1000.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLNoTreeOnRoadTest, "SL.World.015.NoTreeOnRoad", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLNoTreeOnRoadTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	const USLVegetationSettings* const Settings = LoadSettings(*this);
	const USLRoadPlan* const Plan = USLRoadPlan::Load();
	const FSLRoadTestNet Net = FSLRoadTestNet::MakeVeyara(*this);
	FVeyaraGround Ground;
	FString Problem = TEXT("Der Strassenplan ist nicht lesbar");
	const FSLTestEditorWorld Test;
	if (Settings == nullptr || Plan == nullptr || !Net.IsValid() || !Ground.Load(Net, Problem) || USLRoadTool::Build(Test.GetWorld(), *Plan, Problem) == nullptr
		|| !USLRoadTool::PlaceBlocks(Test.GetWorld(), *Plan, Problem))
	{
		AddError(Problem);
		return false;
	}

	const FSLPlantScatter Scatter(Settings->MakeSpecies(), Settings->MakeRules());
	const double HalfCm = Ground.GetHalfSizeCm();
	const FBox2D Map(FVector2D(-HalfCm, -HalfCm), FVector2D(HalfCm, HalfCm));
	const FSLPlantSite Site = FSLPlantSite::Collect(Test.GetWorld(), Map, /*ReachCm*/ 300.0);
	TestTrue(TEXT("Die Karte hat ein Strassennetz"), Site.Clearings.HasRoads());
	const FPavement Pavement(Net);
	const auto Read = [&Ground](const FVector2D& Place, FSLPlantGround& OutGround) { return Ground.Read(Place, OutGround); };

	// Häuser und Gehwege der Baublöcke als Rechtecke aus dem Plan.
	const FVector2D HalfBlock(FSLStreetDims::BlockLengthCm / 2.0 + FSLStreetDims::SidewalkWidthCm, FSLStreetDims::BlockWidthCm / 2.0 + FSLStreetDims::SidewalkWidthCm);
	const auto IsOnBlock = [&](const FVector2D& Place)
	{
		return Plan->Blocks.ContainsByPredicate([&](const FSLPlannedBlock& Block)
		{
			return FMath::Abs(Place.X - Block.XM * 100.0) < HalfBlock.X && FMath::Abs(Place.Y - Block.YM * 100.0) < HalfBlock.Y;
		});
	};

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("NoTreeOnRoad"));
	const auto Check = [&](const TCHAR* Name, const TArray<FSLPlantSpot>& Spots, int32 MinCount)
	{
		int32 RoadCount = 0;
		int32 BlockCount = 0;
		double MinGapCm = FPavement::ReachCm;
		for (const FSLPlantSpot& Spot : Spots)
		{
			const double GapCm = Pavement.GetGapCm(FVector2D(Spot.Location));
			MinGapCm = FMath::Min(MinGapCm, GapCm);
			RoadCount += GapCm < 0.0 ? 1 : 0;
			BlockCount += IsOnBlock(FVector2D(Spot.Location)) ? 1 : 0;
		}
		Log.AddRange(FString(Name) + TEXT(" in der Karte"), Spots.Num(), TEXT("Pflanzen"), MinCount, NoLimit);
		Log.AddRange(FString(Name) + TEXT(" auf Fahrbahn oder Gehweg"), RoadCount, TEXT("Pflanzen"), 0.0, 0.0);
		Log.AddRange(FString(Name) + TEXT(" auf Baubloecken"), BlockCount, TEXT("Pflanzen"), 0.0, 0.0);
		Log.AddRange(FString(Name) + TEXT(": kleinster Abstand zur Strasse"), MinGapCm, TEXT("cm"), 0.0, FPavement::ReachCm);
	};
	const double StartSec = FPlatformTime::Seconds();
	const TArray<FSLPlantSpot> Trees = Scatter.Scatter(Map, ESLPlantLayer::Tree, Site.Clearings, Read);
	Log.AddRange(TEXT("Dauer fuer alle Baeume"), FPlatformTime::Seconds() - StartSec, TEXT("s"), 0.0, 60.0);
	Check(TEXT("Baeume"), Trees, 10000);
	Check(TEXT("Buesche"), Scatter.Scatter(Map, ESLPlantLayer::Bush, Site.Clearings, Read), 10000);

	// Gras: Stichproben an Straßen, die ganze Karte wären 10 Millionen Halmbüschel.
	constexpr double PatchCm = 3200.0;
	constexpr int32 PatchCount = 40;
	FRandomStream Random(15);
	TArray<FSLPlantSpot> Grass;
	for (int32 Index = 0; Index < PatchCount; ++Index)
	{
		const FVector2D Corner = FVector2D(Net.GetRandomPlace(Random, 1500.0)) - FVector2D(PatchCm, PatchCm) / 2.0;
		for (const ESLPlantLayer Layer : { ESLPlantLayer::Grass, ESLPlantLayer::Cover })
		{
			Grass.Append(Scatter.Scatter(FBox2D(Corner, Corner + FVector2D(PatchCm, PatchCm)), Layer, Site.Clearings, Read));
		}
	}
	Check(TEXT("Gras"), Grass, 1000);

	// Straßenbäume stehen im Pflanzstreifen am Bordstein, der Weg daneben bleibt breit genug für zwei Personen.
	constexpr double MinWalkwayCm = 150.0;
	const TArray<FSLPlantSpot> Street = Scatter.ScatterStreets(Map, Site.Curbs);
	const double StripEndCm = FSLStreetDims::CurbWidthCm + Settings->PlantingStripCm;
	int32 WrongCount = 0;
	for (const FSLPlantSpot& Spot : Street)
	{
		const FVector2D Place(Spot.Location);
		const bool bInStrip = Plan->Blocks.ContainsByPredicate([&](const FSLPlannedBlock& Block)
		{
			const FVector2D Inside(HalfBlock.X - FMath::Abs(Place.X - Block.XM * 100.0), HalfBlock.Y - FMath::Abs(Place.Y - Block.YM * 100.0));
			const double DepthCm = FMath::Min(Inside.X, Inside.Y);
			return DepthCm > FSLStreetDims::CurbWidthCm && DepthCm < StripEndCm;
		});
		WrongCount += bInStrip ? 0 : 1;
	}
	Log.AddRange(TEXT("Strassenbaeume"), Street.Num(), TEXT("Baeume"), Plan->Blocks.Num() * 10, NoLimit);
	Log.AddRange(TEXT("Strassenbaeume neben dem Pflanzstreifen"), WrongCount, TEXT("Baeume"), 0.0, 0.0);
	Log.AddRange(TEXT("Freier Gehweg neben der Baumscheibe"), FSLStreetDims::SidewalkWidthCm - StripEndCm, TEXT("cm"), MinWalkwayCm, NoLimit);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLWindRangeTest, "SL.World.015.WindRange", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLWindRangeTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("WindRange"));
	const double Expected[][2] = { { 0.0, 0.0 }, { 10.0, 15.0 }, { 25.0, 60.0 } };
	const FSLTestGame Game;
	USLMaterialParameterSubsystem* const World = Game.GetWorld()->GetSubsystem<USLMaterialParameterSubsystem>();
	const USLPlantShapeTable* const Table = USLPlantShapeTable::Load();
	if (World == nullptr || Table == nullptr)
	{
		AddError(TEXT("Materialwerte der Welt oder SourceData/015_Vegetation fehlen"));
		return false;
	}
	for (const auto& [SpeedMs, TipCm] : Expected)
	{
		// Schräger Wind: Nur das Tempo zählt, nicht die Richtung.
		World->SetWind(FVector(SpeedMs * 0.6, SpeedMs * -0.8, 0.0));
		const double SentCm = World->GetWindTipCm();
		Log.AddRange(FString::Printf(TEXT("Baumspitze bei %.0f m/s"), SpeedMs), SentCm, TEXT("cm"), TipCm * 0.9, TipCm * 1.1);
	}
	double LastCm = -1.0;
	for (double SpeedMs = 0.0; SpeedMs <= FSLWind::MaxSpeedMs; SpeedMs += 0.5)
	{
		const double TipCm = FSLWind::GetTipCm(SpeedMs);
		TestTrue(FString::Printf(TEXT("Mehr Wind biegt mehr: %.1f m/s"), SpeedMs), TipCm > LastCm);
		LastCm = TipCm;
	}
	TestEqual(TEXT("Orkan biegt nicht weiter"), FSLWind::GetTipCm(60.0), 60.0, 0.01);

	// Der Wert kommt nur an der Spitze an, wenn die Eckfarben stimmen: Rot oben voll, unten null.
	for (const FSLPlantShapeRow& Row : Table->Plants)
	{
		const FString Name = Row.Name.ToString();
		const FSLMeshShape Shape = FSLPlantShapes::Build(Row);
		for (const FString& Fault : Shape.FindProblems())
		{
			AddError(Name + TEXT(": ") + Fault);
		}
		double TopCm = -MAX_dbl;
		double BottomShare01 = 1.0;
		double TopShare01 = 0.0;
		bool bBranchMoves = false;
		bool bLeafMoves = false;
		for (const FSLMeshShape::FFace& Face : Shape.Faces)
		{
			if (Face.Colors.Num() != Face.Corners.Num())
			{
				AddError(Name + TEXT(" hat Flaechen ohne Eckfarben"));
				return false;
			}
			for (int32 Corner = 0; Corner < Face.Corners.Num(); ++Corner)
			{
				const FVector& Point = Shape.Points[Face.Corners[Corner]];
				const FColor& Color = Face.Colors[Corner];
				if (Point.Z > TopCm)
				{
					TopCm = Point.Z;
					TopShare01 = Color.R / 255.0;
				}
				BottomShare01 = Point.Z <= 0.0 ? FMath::Min(BottomShare01, Color.R / 255.0) : BottomShare01;
				bBranchMoves |= Color.G > 0;
				bLeafMoves |= Color.B > 0;
			}
		}
		const bool bTree = Row.Form == ESLPlantForm::Broadleaf || Row.Form == ESLPlantForm::Conifer || Row.Form == ESLPlantForm::Palm;
		if (bTree)
		{
			Log.AddTarget(Name + TEXT(": Hoehe"), TopCm / 100.0, TEXT("m"), Row.HeightM, 0.05);
			Log.AddRange(Name + TEXT(": Anteil an der Spitze"), TopShare01, TEXT("Anteil"), 0.9, 1.0);
			TestEqual(Name + TEXT(": Anteil am Boden"), BottomShare01, 0.0, 0.001);
			TestTrue(Name + TEXT(": Aeste bewegen sich"), bBranchMoves);
		}
		TestTrue(Name + TEXT(": Blaetter bewegen sich"), bLeafMoves);
	}

	// Bäume bekommen den vollen Wert, alles Niedrige weniger.
	for (const FSLPlantLookRow& Look : Table->Looks)
	{
		const auto* const Instance = LoadObject<UMaterialInstanceConstant>(nullptr, *(FSLVegetationAssets::GetFolder() / TEXT("MI_Veg_") + Look.Name.ToString()));
		float Share01 = -1.0f;
		if (Instance == nullptr || !Instance->GetScalarParameterValue(FMaterialParameterInfo(SLMaterialParams::SwayShare01), Share01))
		{
			AddError(FString::Printf(TEXT("MI_Veg_%s fehlt oder hat kein SwayShare01"), *Look.Name.ToString()));
			continue;
		}
		TestEqual(Look.Name.ToString() + TEXT(": Bewegung wie in der Tabelle"), Share01, Look.SwayShare01, 0.001f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLGrassRecoverTest, "SL.World.015.GrassRecover", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLGrassRecoverTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	constexpr double RadiusCm = 60.0;
	constexpr double RecoverSec = 4.0;
	FSLVehicleTestRig Rig;
	Rig.AddRoad(200.0);
	UWorld& World = Rig.GetWorld();
	USLFoliageInteractionSubsystem* const Grass = World.GetSubsystem<USLFoliageInteractionSubsystem>();
	if (Grass == nullptr)
	{
		AddError(TEXT("USLFoliageInteractionSubsystem fehlt in der Testwelt"));
		return false;
	}

	// Figur aus einer Kapsel, denn mehr sieht das Gras nicht.
	AActor* const Figure = World.SpawnActor<AActor>();
	UCapsuleComponent* const Capsule = NewObject<UCapsuleComponent>(Figure);
	Capsule->InitCapsuleSize(34.0f, 88.0f);
	Capsule->SetCollisionProfileName(UCollisionProfile::Pawn_ProfileName);
	Figure->SetRootComponent(Capsule);
	Capsule->RegisterComponent();
	const FVector Place(3000.0, 700.0, 90.0);
	Figure->SetActorLocation(Place);
	Rig.Tick();
	Grass->Update(Place);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("GrassRecover"));
	Log.AddRange(TEXT("Unter der Figur niedergedrueckt"), Grass->GetBend01(Place), TEXT("Anteil"), 0.98, 1.0);
	double PressedCm = 0.0;
	for (double DistanceCm = 0.0; DistanceCm < 2.0 * RadiusCm; DistanceCm += 1.0)
	{
		PressedCm = Grass->GetBend01(Place + FVector(DistanceCm, 0.0, 0.0)) > 0.0 ? DistanceCm : PressedCm;
	}
	Log.AddTarget(TEXT("Radius"), PressedCm, TEXT("cm"), RadiusCm, 0.1);

	// Figur geht weg, das Gras richtet sich gleichmäßig auf.
	Figure->SetActorLocation(Place + FVector(0.0, 1500.0, 0.0));
	const double LeftSec = World.GetTimeSeconds();
	double HalfSec = 0.0;
	double UpSec = 0.0;
	while (World.GetTimeSeconds() - LeftSec < 3.0 * RecoverSec)
	{
		Rig.Tick();
		Grass->Update(Place);
		const double Bend01 = Grass->GetBend01(Place);
		const double PassedSec = World.GetTimeSeconds() - LeftSec;
		HalfSec = Bend01 > 0.5 ? PassedSec : HalfSec;
		UpSec = Bend01 > 0.0 ? PassedSec : UpSec;
	}
	Log.AddRange(TEXT("Halb aufgerichtet"), HalfSec, TEXT("s"), RecoverSec / 2.0 - 0.25, RecoverSec / 2.0 + 0.25);
	Log.AddRange(TEXT("Ganz aufgerichtet"), UpSec, TEXT("s"), RecoverSec - 0.5, RecoverSec + 0.5);

	// Autos drücken auf ihrer ganzen Grundfläche.
	const ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
	if (Vehicle == nullptr)
	{
		return false;
	}
	const FVector Car = Vehicle->GetActorLocation();
	Grass->Update(Car);
	for (const FVector& Offset : { FVector::ZeroVector, FVector(150.0, 60.0, 0.0), FVector(-150.0, -60.0, 0.0) })
	{
		TestTrue(TEXT("Unter dem Auto liegt das Gras"), Grass->GetBend01(Car + Offset) > 0.5);
	}
	TestEqual(TEXT("5 m neben dem Auto steht es"), Grass->GetBend01(Car + FVector(0.0, 500.0, 0.0)), 0.0);

	// Wandert die Kamera, bleiben Spuren an ihrem Ort, und Neues ist unberührt.
	FSLGrassTracks Tracks(4000.0, RecoverSec);
	Tracks.MoveTo(FVector2D(0.0, 0.0));
	Tracks.Press(FVector2D(1900.0, 0.0), RadiusCm, 10.0);
	Tracks.MoveTo(FVector2D(1500.0, 300.0));
	TestTrue(TEXT("Spur bleibt liegen"), Tracks.GetBend01(FVector2D(1900.0, 0.0), 10.0) > 0.95);
	TestEqual(TEXT("Neues Gras steht"), Tracks.GetBend01(FVector2D(3400.0, 300.0), 10.0), 0.0);
	Tracks.MoveTo(FVector2D(90000.0, 0.0));
	Tracks.MoveTo(FVector2D(1500.0, 300.0));
	TestEqual(TEXT("Nach einer weiten Reise ist die Spur weg"), Tracks.GetBend01(FVector2D(1900.0, 0.0), 10.0), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLTreeCrashTest, "SL.World.015.TreeCrash", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLTreeCrashTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	constexpr double CrashKmh = 50.0;
	constexpr double TreeM = 60.0;
	const USLVegetationSettings* const Settings = LoadSettings(*this);
	const USLVegetationDef* const Thick = FSLVegetationAssets::LoadSpecies(TEXT("DatePalm"));
	const USLVegetationDef* const Thin = FSLVegetationAssets::LoadSpecies(TEXT("Almond"));
	if (Settings == nullptr || Thick == nullptr || Thin == nullptr)
	{
		AddError(TEXT("Baumarten fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	TestEqual(TEXT("Stamm der Dattelpalme in cm"), Thick->TrunkCm, 40.0f, 0.1f);

	FSLMeasureLog Log(*this, MeasureFolder, TEXT("TreeCrash"));
	for (const USLVegetationDef* const Species : { Thick, Thin })
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(150.0);
		ASLTree* const Tree = Rig.GetWorld().SpawnActor<ASLTree>(FVector(TreeM * 100.0, 0.0, 0.0), FRotator::ZeroRotator);
		Tree->SetSpecies(Species);
		const ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		const TStrongObjectPtr<USLTestListener> Listener(NewObject<USLTestListener>());
		USLEventBus* const Bus = USLEventBus::Get(&Rig.GetWorld());
		FSLEventHandle Handle = Bus->Subscribe(SLTags::Event_Vehicle_Impact, FSLEventDelegate::CreateUObject(Listener.Get(), &USLTestListener::OnEvent));
		const FCrashRun Run = DriveAgainst(Rig, *Vehicle, CrashKmh, TreeM);
		// Aufpralle sammelt der Bus 0,1 s lang. Der Test gibt dafür eine spätere Uhrzeit vor.
		Bus->DispatchQueued(FPlatformTime::Seconds() + 1.0);
		Bus->Unsubscribe(Handle);
		const int32 HitCount = Listener->Hits.FilterByPredicate([Tree](const FSLHitInfo& Hit) { return Hit.Target == Tree; }).Num();

		const FString Name = Species->GetName();
		Log.AddTarget(Name + TEXT(": Tempo vor dem Baum"), Run.BeforeKmh, TEXT("km/h"), CrashKmh, 0.05);
		if (Species == Thick)
		{
			Log.AddRange(Name + TEXT(": Tempo eine Sekunde spaeter"), FMath::Abs(Run.AfterKmh), TEXT("km/h"), 0.0, 10.0);
			TestTrue(TEXT("Das Auto bleibt vor dem Stamm"), Run.DistanceM < TreeM);
			TestTrue(TEXT("Der Baum meldet den Aufprall"), HitCount >= 1);
		}
		else
		{
			// Rollwiderstand und Luft kosten in dieser Zeit knapp 2 km/h.
			Log.AddTarget(Name + TEXT(": Tempo nach dem Durchfahren"), Run.AfterKmh, TEXT("km/h"), Run.BeforeKmh * (1.0 - Settings->BushSlow01), 0.06);
			TestTrue(TEXT("Das Auto faehrt durch einen duennen Baum"), Run.DistanceM > TreeM);
			TestEqual(TEXT("Kein Aufprall"), HitCount, 0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSLVegetationGraphsTest, "SL.World.015.Graphs", EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVegetationGraphsTest::RunTest(const FString& Parameters)
{
	using namespace SLVegetationTests;

	const USLVegetationSettings* const Settings = LoadSettings(*this);
	if (Settings == nullptr)
	{
		return false;
	}
	// Artenzahl nach Modul 015: 8 Bäume, 6 Büsche, 6 Gräser, 4 Bodendecker
	const TArray<int32> ExpectedCounts = { 8, 6, 6, 4 };
	const TArray<FSLPlantSpecies> Species = Settings->MakeSpecies();
	for (int32 Layer = 0; Layer < ExpectedCounts.Num(); ++Layer)
	{
		const int32 Count = Species.FilterByPredicate([Layer](const FSLPlantSpecies& Kind) { return static_cast<int32>(Kind.Layer) == Layer; }).Num();
		TestEqual(FString::Printf(TEXT("Arten in Schicht %d"), Layer), Count, ExpectedCounts[Layer]);
	}

	for (const ESLPlantSet Set : { ESLPlantSet::Woody, ESLPlantSet::Ground, ESLPlantSet::Street })
	{
		const FString Name = FSLVegetationAssets::GetGraphName(Set);
		const UPCGGraph* const Graph = FSLVegetationAssets::LoadGraph(Set);
		if (Graph == nullptr)
		{
			AddError(Name + TEXT(" fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
			continue;
		}
		const USLPlantScatterSettings* Plants = nullptr;
		int32 SpawnerCount = 0;
		int32 SlowingCount = 0;
		int32 BlockingCount = 0;
		for (const UPCGNode* const Node : Graph->GetNodes())
		{
			Plants = Plants != nullptr ? Plants : Cast<USLPlantScatterSettings>(Node->GetSettings());
			const auto* const Spawner = Cast<UPCGStaticMeshSpawnerSettings>(Node->GetSettings());
			const auto* const Selector = Spawner != nullptr ? Cast<UPCGMeshSelectorByAttribute>(Spawner->MeshSelectorParameters) : nullptr;
			if (Selector == nullptr)
			{
				continue;
			}
			++SpawnerCount;
			TestTrue(Name + TEXT(": Attribut mit dem Mesh"), Selector->AttributeName == SLPlantPins::Mesh);
			SlowingCount += Selector->TemplateDescriptor.ComponentClass == USLBushComponent::StaticClass() ? 1 : 0;
			BlockingCount += Selector->TemplateDescriptor.BodyInstance.GetCollisionProfileName() == UCollisionProfile::BlockAll_ProfileName ? 1 : 0;
		}
		TestTrue(Name + TEXT(" verteilt nach DA_VegetationSettings"), Plants != nullptr && Plants->Vegetation == Settings && Plants->Set == Set);
		TestEqual(Name + TEXT(": Spawner"), SpawnerCount, SLPlantPins::GetGroups(Set).Num());
		TestEqual(Name + TEXT(": Gruppen, die Autos aufhalten"), BlockingCount, Set == ESLPlantSet::Ground ? 0 : 1);
		TestEqual(Name + TEXT(": Gruppen, die Autos bremsen"), SlowingCount, Set == ESLPlantSet::Woody ? 2 : Set == ESLPlantSet::Street ? 1 : 0);
	}
	return true;
}

#endif
