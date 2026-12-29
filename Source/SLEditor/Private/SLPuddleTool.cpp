#include "SLPuddleTool.h"

#include "Async/ParallelFor.h"
#include "CollisionQueryParams.h"
#include "Editor.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ScopedSlowTask.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "ScopedTransaction.h"
#include "SLBuilding.h"
#include "SLLog.h"
#include "SLPartitionAssets.h"
#include "SLPartitionSetup.h"
#include "SLPuddleFinder.h"
#include "SLPuddleMask.h"
#include "SLPuddleMaskActor.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadNetwork.h"
#include "SLRoadSettings.h"
#include "SLStreamingSettings.h"
#include "SLSurfaceTypes.h"
#include "SLVegetationTool.h"

namespace
{
	const TCHAR* const PuddleFolder = TEXT("Pfuetzen");

	/** So weit wird neben Fahrbahn und Haus gesucht: Gehweg, Parkplatz, Hof. */
	constexpr double RoadReachCm = 700.0;
	constexpr double BuildingReachCm = 1200.0;

	/** 8 m Rand: So weit reicht keine Senke, in der noch Wasser steht, und benachbarte Kacheln passen zusammen. */
	constexpr int32 MarginCellCount = 32;

	/** Alle Kacheln, die eine Fläche berührt. */
	void AddTiles(const FBox2D& Area, TSet<FIntPoint>& OutTiles)
	{
		const FIntPoint Low(FMath::FloorToInt32(Area.Min.X / USLPuddleMask::SizeCm), FMath::FloorToInt32(Area.Min.Y / USLPuddleMask::SizeCm));
		const FIntPoint High(FMath::FloorToInt32(Area.Max.X / USLPuddleMask::SizeCm), FMath::FloorToInt32(Area.Max.Y / USLPuddleMask::SizeCm));
		for (int32 Y = Low.Y; Y <= High.Y; ++Y)
		{
			for (int32 X = Low.X; X <= High.X; ++X)
			{
				OutTiles.Add(FIntPoint(X, Y));
			}
		}
	}

	/** Umgebung aller Straßen, Kreuzungen und Häuser. */
	TArray<FBox2D> FindAreas(UWorld& World, TConstArrayView<FSLPuddleRoad> Roads, const ASLRoadNetwork* Network)
	{
		TArray<FBox2D> Areas;
		for (const FSLPuddleRoad& Road : Roads)
		{
			FBox2D& Area = Areas.Add_GetRef(FBox2D(ForceInit));
			Area += Road.Start;
			Area += Road.End;
			Area = Area.ExpandBy(Road.HalfWidthCm + RoadReachCm);
		}
		if (Network != nullptr)
		{
			constexpr double JunctionReachCm = 2500.0;
			for (const FSLJunctionRecord& Junction : Network->GetJunctions())
			{
				const FVector2D Center(Junction.Position);
				Areas.Add(FBox2D(Center, Center).ExpandBy(JunctionReachCm));
			}
		}
		for (TActorIterator<ASLBuilding> It(&World); It; ++It)
		{
			const FBox Bounds = It->GetComponentsBoundingBox();
			if (Bounds.IsValid)
			{
				Areas.Add(FBox2D(FVector2D(Bounds.Min), FVector2D(Bounds.Max)).ExpandBy(BuildingReachCm));
			}
		}
		return Areas;
	}

	bool AddMask(UWorld& World, const FIntPoint& Tile, const FSLPuddleGround& Ground)
	{
		const TArray<float> Hollows = FSLPuddleFinder::FindHollows(Ground);
		TArray<uint8> Depths;
		Depths.SetNumUninitialized(USLPuddleMask::CellCount * USLPuddleMask::CellCount);
		for (int32 Row = 0; Row < USLPuddleMask::CellCount; ++Row)
		{
			for (int32 Column = 0; Column < USLPuddleMask::CellCount; ++Column)
			{
				const int32 From = (Row + MarginCellCount) * Ground.ColumnCount + Column + MarginCellCount;
				Depths[Row * USLPuddleMask::CellCount + Column] = USLPuddleMask::ToByte(Hollows[From]);
			}
		}
		if (!Depths.ContainsByPredicate([](uint8 Depth) { return Depth > 0; }))
		{
			return false;
		}
		const FVector2D Center = (FVector2D(Tile) + FVector2D(0.5, 0.5)) * USLPuddleMask::SizeCm;
		ASLPuddleMaskActor* const Actor = World.SpawnActor<ASLPuddleMaskActor>(FVector(Center, 0.0), FRotator::ZeroRotator);
		if (Actor == nullptr)
		{
			return false;
		}
		Actor->Modify();
		Actor->GetMask().Pack(Tile, Depths);
		Actor->SetActorLabel(FString::Printf(TEXT("Pfuetzen_%d_%d"), Tile.X, Tile.Y));
		Actor->SetFolderPath(PuddleFolder);
		return true;
	}

	void RunPuddleBuild(UWorld* World)
	{
		int32 TileCount = 0;
		FString Problem = TEXT("Nur im Editor und bei beendetem Spieltest moeglich");
		if (World == nullptr || World->WorldType != EWorldType::Editor || !USLPuddleTool::Build(*World, TileCount, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Pfuetzen nicht berechnet: %s"), *Problem);
			return;
		}
		const USLStreamingSettings* const Streaming = World->IsPartitionedWorld() ? FSLPartitionAssets::LoadSettings() : nullptr;
		if (Streaming != nullptr)
		{
			FSLPartitionSetup::AssignActors(*World, *Streaming);
		}
		UE_LOG(LogSLEditor, Display, TEXT("%d Kacheln mit Pfuetzen. Jetzt File > Save All"), TileCount);
	}

	const FAutoConsoleCommandWithWorld PuddleBuildCommand(
		TEXT("sl.Puddle.Build"),
		TEXT("Sucht alle Senken an Strassen und Haeusern und legt fest, wo Pfuetzen stehen"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunPuddleBuild));
}

bool USLPuddleTool::Build(UWorld& World, int32& OutTileCount, FString& OutProblem)
{
	OutTileCount = 0;
	FBox Bounds = USLVegetationTool::GetGroundBounds(World);
	for (TActorIterator<ASLBuilding> It(&World); It; ++It)
	{
		Bounds += It->GetComponentsBoundingBox();
	}
	if (!Bounds.IsValid)
	{
		OutProblem = TEXT("Die Karte hat weder Gelaende noch Haeuser");
		return false;
	}

	const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(World);
	const TArray<FSLPuddleRoad> Roads = Network != nullptr ? FSLPuddleFinder::MakeRoads(Network->GetRoads(), USLRoadGraphSubsystem::LoadSettings()) : TArray<FSLPuddleRoad>();
	const TArray<FBox2D> Areas = FindAreas(World, Roads, Network);
	TSet<FIntPoint> Tiles;
	for (const FBox2D& Area : Areas)
	{
		AddTiles(Area, Tiles);
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "BuildPuddles", "Pf\u00FCtzen berechnen"));
	TArray<ASLPuddleMaskActor*> OldMasks;
	for (TActorIterator<ASLPuddleMaskActor> It(&World); It; ++It)
	{
		OldMasks.Add(*It);
	}
	for (ASLPuddleMaskActor* const OldMask : OldMasks)
	{
		World.EditorDestroyActor(OldMask, /*bShouldModifyLevel*/ true);
	}

	FScopedSlowTask Progress(static_cast<float>(Tiles.Num()), NSLOCTEXT("SLEditor", "BuildPuddlesProgress", "Pf\u00FCtzen berechnen"));
	Progress.MakeDialog(/*bShowCancelButton*/ true);
	for (const FIntPoint& Tile : Tiles)
	{
		if (Progress.ShouldCancel())
		{
			OutProblem = TEXT("Abgebrochen. Mit Strg+Z kommen die alten Pfuetzen zurueck");
			return false;
		}
		Progress.EnterProgressFrame();
		FSLPuddleGround Ground = Measure(World, Tile, Areas, FDoubleInterval(Bounds.Min.Z, Bounds.Max.Z));
		FSLPuddleFinder::AddRelief(Ground, Roads);
		OutTileCount += AddMask(World, Tile, Ground) ? 1 : 0;
	}
	return true;
}

FSLPuddleGround USLPuddleTool::Measure(const UWorld& World, const FIntPoint& Tile, TConstArrayView<FBox2D> Areas, const FDoubleInterval& HeightsCm)
{
	constexpr int32 SideCount = USLPuddleMask::CellCount + 2 * MarginCellCount;
	FSLPuddleGround Ground;
	Ground.ColumnCount = SideCount;
	Ground.RowCount = SideCount;
	Ground.SpacingCm = USLPuddleMask::CellCm;
	Ground.FirstPoint = FVector2D(Tile) * USLPuddleMask::SizeCm + FVector2D(0.5 - MarginCellCount, 0.5 - MarginCellCount) * USLPuddleMask::CellCm;
	Ground.HeightsCm.Init(FSLPuddleGround::OutsideCm, SideCount * SideCount);
	Ground.Surfaces.Init(FSLPuddleGround::Outside, SideCount * SideCount);

	const FBox2D Whole(Ground.FirstPoint, Ground.FirstPoint + FVector2D(SideCount, SideCount) * Ground.SpacingCm);
	TArray<FBox2D> Near;
	for (const FBox2D& Area : Areas)
	{
		if (Area.Intersect(Whole))
		{
			Near.Add(Area);
		}
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(SLPuddle), /*bTraceComplex*/ true);
	Params.bReturnPhysicalMaterial = true;
	const FCollisionObjectQueryParams Kinds(ECC_TO_BITFIELD(ECC_WorldStatic));
	// Eine Zeile je Aufgabe: Jede schreibt nur in ihre eigenen Zellen, und die Karte ändert sich dabei nicht.
	ParallelFor(TEXT("SLPuddleMeasure"), SideCount, /*MinBatchSize*/ 8, [&](int32 Row)
	{
		for (int32 Index = Row * SideCount; Index < (Row + 1) * SideCount; ++Index)
		{
			const FVector2D Place = Ground.FirstPoint + FVector2D(Index - Row * SideCount, Row) * Ground.SpacingCm;
			if (!Near.ContainsByPredicate([&Place](const FBox2D& Area) { return Area.IsInside(Place); }))
			{
				continue;
			}
			FHitResult Hit;
			if (!World.LineTraceSingleByObjectType(Hit, FVector(Place, HeightsCm.Max), FVector(Place, HeightsCm.Min), Kinds, Params))
			{
				continue;
			}
			const UPhysicalMaterial* const Material = Hit.PhysMaterial.Get();
			const int32 Surface = Material != nullptr ? FSLSurfaceTypes::FindIndex(Material->SurfaceType) : INDEX_NONE;
			// Auf Dächern hat ein Haus auch Beton. Dort zählt es trotzdem als Wand.
			const bool bIsGround = Surface != INDEX_NONE && Cast<ASLBuilding>(Hit.GetActor()) == nullptr;
			Ground.HeightsCm[Index] = static_cast<float>(Hit.ImpactPoint.Z);
			Ground.Surfaces[Index] = bIsGround ? static_cast<uint8>(Surface) : FSLPuddleGround::NoSurface;
		}
	});
	return Ground;
}

void USLPuddleTool::RunFromMenu()
{
	RunPuddleBuild(GEditor != nullptr ? GEditor->GetEditorWorldContext().World() : nullptr);
}
