#include "SLRoadTool.h"

#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/ScopedSlowTask.h"
#include "SLBlockTool.h"
#include "SLJunction.h"
#include "SLLaneBuilder.h"
#include "SLLog.h"
#include "SLRoadAssets.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphBuilder.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadNetwork.h"
#include "SLRoadPath.h"
#include "SLRoadPlan.h"
#include "SLRoadSettings.h"
#include "SLRoadSpline.h"
#include "SLRoadTerrain.h"
#include "SLRoadType.h"
#include "ScopedTransaction.h"
#include "WorldPartition/WorldPartition.h"

namespace
{
	const TCHAR* const RoadFolder = TEXT("Strassen");
	const TCHAR* const JunctionFolder = TEXT("Kreuzungen");

	/** Meldungen, die sl.Road.Check ausgibt. Mehr hilft niemandem. */
	constexpr int32 MaxShownProblemCount = 50;

	bool IsUsable(const UWorld* World)
	{
		if (World != nullptr && World->WorldType == EWorldType::Editor)
		{
			return true;
		}
		UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
		return false;
	}

	void RunRoadRebuild(UWorld* World)
	{
		if (IsUsable(World))
		{
			const double StartSec = FPlatformTime::Seconds();
			const int32 Count = USLRoadTool::Rebuild(*World);
			USLLaneBuilder::RequestRebuild();
			UE_LOG(LogSLEditor, Display, TEXT("%d Strassen und Kreuzungen in %.1f s gebaut. Jetzt File > Save All"), Count, FPlatformTime::Seconds() - StartSec);
		}
	}

	void RunRoadCheck(UWorld* World)
	{
		if (!IsUsable(World))
		{
			return;
		}
		const TArray<FString> Problems = USLRoadTool::FindProblems(*World);
		for (int32 Index = 0; Index < FMath::Min(Problems.Num(), MaxShownProblemCount); ++Index)
		{
			UE_LOG(LogSLEditor, Warning, TEXT("%s"), *Problems[Index]);
		}
		if (const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(*World))
		{
			UE_LOG(LogSLEditor, Display, TEXT("%d Strassen, %d Kreuzungen, %d Maengel"), Network->GetRoads().Num(), Network->GetJunctions().Num(), Problems.Num());
		}
	}

	void RunFitTerrain(UWorld* World)
	{
		if (!IsUsable(World))
		{
			return;
		}
		const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(*World);
		int32 ChangedCount = 0;
		FString Problem = TEXT("Die Karte hat keine Strassen");
		if (Network == nullptr
			|| !FSLRoadTerrain::FitLandscape(*World, Network->GetRoads(), Network->GetJunctions(), USLRoadGraphSubsystem::LoadSettings(), ChangedCount, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Gelaende nicht angepasst: %s"), *Problem);
			return;
		}
		UE_LOG(LogSLEditor, Display, TEXT("Gelaende an %d Punkten angepasst. Danach Build > Build Nanite Data und File > Save All"), ChangedCount);
	}

	const FAutoConsoleCommandWithWorld RoadRebuildCommand(
		TEXT("sl.Road.Rebuild"),
		TEXT("Baut alle geladenen Strassen und Kreuzungen, das Strassennetz und das Spurnetz neu"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunRoadRebuild));

	const FAutoConsoleCommandWithWorld RoadCheckCommand(
		TEXT("sl.Road.Check"),
		TEXT("Nennt offene Enden, zu enge Kurven, zu steile Strecken und veraltete Strassen"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunRoadCheck));

	const FAutoConsoleCommandWithWorld FitTerrainCommand(
		TEXT("sl.Road.FitTerrain"),
		TEXT("Zieht das Gelaende an die Strassen heran, mit Randstreifen und Boeschung"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunFitTerrain));

	/** Typen des Plans, jeder nur einmal geladen. false mit Grund, wenn einer fehlt. */
	bool LoadTypes(const USLRoadPlan& Plan, TMap<FName, USLRoadType*>& OutTypes, FString& OutProblem)
	{
		TSet<FName> Names;
		for (const FSLPlannedArm& Arm : Plan.Arms)
		{
			Names.Add(Arm.RoadType);
		}
		for (const FSLPlannedRoad& Road : Plan.Roads)
		{
			Names.Add(Road.RoadType);
		}
		for (const FName Name : Names)
		{
			USLRoadType* const Type = FSLRoadAssets::LoadType(Name.ToString());
			if (Type == nullptr)
			{
				OutProblem = FString::Printf(TEXT("DA_RoadType_%s fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), *Name.ToString());
				return false;
			}
			OutTypes.Add(Name, Type);
		}
		return true;
	}

	template <typename PieceType>
	PieceType* AddPiece(UWorld& World, UClass& Class, const FVector& Place, const FString& Label, const TCHAR* Folder)
	{
		PieceType* const Piece = World.SpawnActor<PieceType>(&Class, Place, FRotator::ZeroRotator);
		if (Piece != nullptr)
		{
			Piece->SetActorLabel(Label);
			Piece->SetFolderPath(Folder);
		}
		return Piece;
	}

	/** true, wenn der Actor zu diesem Eintrag geladen ist oder in einem nicht geladenen Teil der Karte liegt. */
	bool Exists(UWorld& World, const TSet<FGuid>& Loaded, const FGuid& Id)
	{
		const UWorldPartition* const Partition = World.GetWorldPartition();
		return Loaded.Contains(Id) || (Partition != nullptr && Partition->GetActorDescInstance(Id) != nullptr);
	}

	TSet<FGuid> FindLoadedPieces(UWorld& World)
	{
		TSet<FGuid> Loaded;
		for (TActorIterator<ASLRoadPiece> It(&World); It; ++It)
		{
			Loaded.Add(It->GetActorGuid());
		}
		return Loaded;
	}

	void CheckTypes(const ASLRoadNetwork& Network, TArray<FString>& OutProblems)
	{
		TSet<FName> Checked;
		for (const FSLRoadRecord& Road : Network.GetRoads())
		{
			if (!Checked.Contains(Road.Profile.ZoneProfile))
			{
				Checked.Add(Road.Profile.ZoneProfile);
				OutProblems.Append(USLLaneBuilder::FindProblems(Road.Profile));
			}
		}
	}
}

ASLRoadNetwork* USLRoadTool::Build(UWorld& World, const USLRoadPlan& Plan, FString& OutProblem)
{
	if (TActorIterator<ASLRoadPiece>(&World))
	{
		OutProblem = TEXT("Die Karte hat schon Strassen. Zum Ersetzen im Outliner die Ordner Strassen und Kreuzungen loeschen");
		return nullptr;
	}
	TMap<FName, USLRoadType*> Types;
	UClass* const JunctionClass = FSLRoadAssets::LoadClass(TEXT("BP_Junction"));
	UClass* const RoadClass = FSLRoadAssets::LoadClass(TEXT("BP_RoadSpline"));
	ASLRoadNetwork* const Network = ASLRoadNetwork::FindOrCreate(World);
	OutProblem = TEXT("Assets von Modul 011 fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
	if (JunctionClass == nullptr || RoadClass == nullptr || Network == nullptr || !LoadTypes(Plan, Types, OutProblem))
	{
		return nullptr;
	}

	const FScopedTransaction Transaction(NSLOCTEXT("SLEditor", "BuildRoads", "Stra\u00DFen anlegen"));
	FScopedSlowTask Progress(static_cast<float>(Plan.Junctions.Num() + Plan.Roads.Num()), NSLOCTEXT("SLEditor", "BuildRoadsProgress", "Stra\u00DFen anlegen"));
	OutProblem = TEXT("Der Editor legt nicht alle Strassen an. Mit Strg+Z rueckgaengig machen");
	{
		const ASLRoadNetwork::FBatch Batch(*Network);
		// Erst die Kreuzungen, dann rasten die Straßen an ihren Armen ein.
		for (const FSLPlannedJunction& Planned : Plan.Junctions)
		{
			Progress.EnterProgressFrame();
			TArray<FSLJunctionArmSetup> Arms;
			for (const FSLPlannedArm& Arm : Plan.Arms)
			{
				if (Arm.Junction == Planned.Name)
				{
					Arms.Add({ static_cast<float>(Arm.YawDeg), Types[Arm.RoadType], Arm.bInbound, Arm.bSidewalk });
				}
			}
			ASLJunction* const Junction = AddPiece<ASLJunction>(World, *JunctionClass, Planned.GetPlace(), Planned.Name.ToString(), JunctionFolder);
			if (Junction == nullptr)
			{
				return nullptr;
			}
			Junction->SetUp(Arms, Planned.bHasLights, static_cast<float>(Planned.LightOffsetSec));
			Junction->Rebuild(/*bForce*/ true);
		}
		for (const FSLPlannedRoad& Planned : Plan.Roads)
		{
			Progress.EnterProgressFrame();
			const TArray<FSLRoadKnot> Knots = Plan.GetKnots(Planned.Name);
			ASLRoadSpline* const Road = AddPiece<ASLRoadSpline>(World, *RoadClass, Knots[0].Position, Planned.Name.ToString(), RoadFolder);
			if (Road == nullptr)
			{
				return nullptr;
			}
			Road->SetUp(*Types[Planned.RoadType], Knots, Planned.LeftEdge, Planned.RightEdge);
			Road->Rebuild(/*bForce*/ true);
		}
	}
	OutProblem.Reset();
	return Network;
}

bool USLRoadTool::PlaceBlocks(UWorld& World, const USLRoadPlan& Plan, FString& OutProblem)
{
	const TArray<const USLBuildingDef*> Buildings = USLBlockTool::LoadBuildings();
	if (Buildings.IsEmpty())
	{
		OutProblem = TEXT("Gebaeude fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		return false;
	}
	for (const FSLPlannedBlock& Block : Plan.Blocks)
	{
		const FVector Center = FVector(Block.XM * 100.0, Block.YM * 100.0, USLBlockTool::RoadAboveGroundCm);
		if (USLBlockTool::Place(World, Center, Buildings, Block.Name.ToString(), OutProblem, /*bWithRoad*/ false) == nullptr)
		{
			return false;
		}
	}
	return true;
}

int32 USLRoadTool::Rebuild(UWorld& World)
{
	ASLRoadNetwork* const Network = ASLRoadNetwork::Find(World);
	int32 Count = 0;
	if (Network == nullptr)
	{
		return Count;
	}
	const ASLRoadNetwork::FBatch Batch(*Network);
	const TSet<FGuid> Loaded = FindLoadedPieces(World);
	TArray<FGuid> Lost;
	for (const FSLRoadRecord& Road : Network->GetRoads())
	{
		if (!Exists(World, Loaded, Road.Id))
		{
			Lost.Add(Road.Id);
		}
	}
	for (const FSLJunctionRecord& Junction : Network->GetJunctions())
	{
		if (!Exists(World, Loaded, Junction.Id))
		{
			Lost.Add(Junction.Id);
		}
	}
	for (const FGuid& Id : Lost)
	{
		Network->Remove(Id);
	}
	for (TActorIterator<ASLJunction> It(&World); It; ++It, ++Count)
	{
		It->Rebuild(/*bForce*/ true);
	}
	for (TActorIterator<ASLRoadSpline> It(&World); It; ++It, ++Count)
	{
		It->Rebuild(/*bForce*/ true);
	}
	return Count;
}

TArray<FString> USLRoadTool::FindProblems(UWorld& World)
{
	const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(World);
	if (Network == nullptr)
	{
		return { TEXT("Die Karte hat keine Strassen") };
	}
	const USLRoadSettings& Settings = USLRoadGraphSubsystem::LoadSettings();
	const FSLRoadRules Rules = Settings.MakeRules();

	// Das Netz merkt sich seine Mängel nur bis zum Schließen der Karte, deshalb neu rechnen.
	TArray<FString> Problems;
	const FSLRoadGraph Graph(FSLRoadGraphBuilder::Build(Network->GetRoads(), Network->GetJunctions(), Rules, Problems));
	for (const FSLRoadRecord& Road : Network->GetRoads())
	{
		for (const FString& Problem : FSLRoadPath::Make(Road.Knots, Rules).FindProblems(Road.Profile))
		{
			Problems.Add(Road.Name + TEXT(": ") + Problem);
		}
	}
	const int32 UnreachableCount = Graph.FindUnreachableEdges().Num();
	if (UnreachableCount > 0)
	{
		Problems.Add(FString::Printf(TEXT("%d Fahrtrichtungen sind nicht erreichbar oder fuehren nirgends hin"), UnreachableCount));
	}
	CheckTypes(*Network, Problems);

	const TSet<FGuid> Loaded = FindLoadedPieces(World);
	for (TActorIterator<ASLRoadPiece> It(&World); It; ++It)
	{
		if (!It->IsUpToDate(Settings))
		{
			Problems.Add(It->GetActorLabel() + TEXT(": passt nicht mehr zum Netz, sl.Road.Rebuild ausfuehren"));
		}
	}
	for (const FSLRoadRecord& Road : Network->GetRoads())
	{
		if (!Exists(World, Loaded, Road.Id))
		{
			Problems.Add(Road.Name + TEXT(": steht im Netz, aber nicht mehr in der Karte"));
		}
	}
	return Problems;
}
