#include "SLMapTool.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "FileHelpers.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Landscape.h"
#include "LandscapeEditTypes.h"
#include "LandscapeProxy.h"
#include "LandscapeSubsystem.h"
#include "Misc/App.h"
#include "SLAssetWriter.h"
#include "SLBlockTool.h"
#include "SLBuilding.h"
#include "SLBuildingTypes.h"
#include "SLHeightmapTool.h"
#include "SLLampTool.h"
#include "SLLaneBuilder.h"
#include "SLLightAssets.h"
#include "SLLightTool.h"
#include "SLLog.h"
#include "SLPartitionAssets.h"
#include "SLPartitionSetup.h"
#include "SLPostProcessBase.h"
#include "SLPuddleTool.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadNetwork.h"
#include "SLRoadPlan.h"
#include "SLRoadTerrain.h"
#include "SLRoadTool.h"
#include "SLSkyRig.h"
#include "SLStreamingSettings.h"
#include "SLStreetBlock.h"
#include "SLVegetationTool.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "WorldPartition/WorldPartition.h"

namespace
{
	/** Halbe Höhe der Kapsel von APlayerStart und Luft darunter, damit der Editor keinen Platzmangel meldet. */
	constexpr double StartHalfHeightCm = 92.0;
	constexpr double StartGapCm = 11.0;

	/** So tief sucht die Prüfung den Boden unter dem Startplatz. */
	constexpr double MaxStartDropCm = 50.0;

	const TCHAR* const RunAssetScript = TEXT("Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");

	void RunCreateMap(const TArray<FString>& Arguments)
	{
		USLMapTool::RunCommand(USLMapTool::MapPackageName, Arguments, [](FString& OutProblem) { return USLMapTool::Create(OutProblem); });
	}

	void RunCreateWorld(const TArray<FString>& Arguments)
	{
		USLMapTool::RunCommand(USLMapTool::WorldPackageName, Arguments, [](FString& OutProblem) { return USLMapTool::CreateWorld(OutProblem); });
	}

	const FAutoConsoleCommand CreateMapCommand(
		TEXT("sl.Map.Create"),
		TEXT("Legt L_M1 mit Gelaende, Strassenblock und Beleuchtung an, wenn es sie noch nicht gibt. Quit beendet danach den Editor"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunCreateMap));

	const FAutoConsoleCommand CreateWorldCommand(
		TEXT("sl.Map.CreateWorld"),
		TEXT("Legt L_Veyara mit Strassennetz, 20 Bloecken und World Partition an, wenn es sie noch nicht gibt. Quit beendet danach den Editor"),
		FConsoleCommandWithArgsDelegate::CreateStatic(&RunCreateWorld));

	/** Baut die Nanite-Daten wie Build > Build Nanite Data. */
	void BuildLandscapeNanite(UWorld& World)
	{
		// [PRÜFEN: Aufruf in 5.9] Ohne Nanite-Daten bleibt das Gelände sichtbar, nur gröber.
		if (ULandscapeSubsystem* const Subsystem = World.GetSubsystem<ULandscapeSubsystem>())
		{
			Subsystem->BuildNanite(UE::Landscape::EBuildFlags::None);
		}
		for (TActorIterator<ALandscapeProxy> It(&World); It; ++It)
		{
			if (!It->IsNaniteMeshUpToDate())
			{
				UE_LOG(LogSLEditor, Warning, TEXT("Nanite-Daten des Gelaendes fehlen. In der neuen Karte Build > Build Nanite Data, dann File > Save All"));
				return;
			}
		}
	}

	bool AddPlayerStart(UWorld& World)
	{
		APlayerStart* const Start = World.SpawnActor<APlayerStart>(USLMapTool::GetStartLocation(), FRotator::ZeroRotator);
		if (Start == nullptr)
		{
			return false;
		}
		// Der Startplatz muss geladen sein, bevor es eine Figur gibt, um die herum die Karte nachlädt.
		Start->SetIsSpatiallyLoaded(false);
		Start->SetActorLabel(TEXT("PlayerStart"));
		return true;
	}

	template <typename ActorType>
	void CheckCount(UWorld& World, const TCHAR* Name, int32 ExpectedCount, TArray<FString>& OutProblems)
	{
		int32 Count = 0;
		for (TActorIterator<ActorType> It(&World); It; ++It)
		{
			++Count;
		}
		if (Count != ExpectedCount)
		{
			OutProblems.Add(FString::Printf(TEXT("%s: %d in der Karte, erwartet %d"), Name, Count, ExpectedCount));
		}
	}

	void CheckPlayerStart(UWorld& World, const APlayerStart& Start, TArray<FString>& OutProblems)
	{
		const FVector Location = Start.GetActorLocation();
		const FCollisionShape Body = Start.GetCapsuleComponent()->GetCollisionShape();
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(SLPlayerStart), /*bTraceComplex*/ false, &Start);
		if (World.OverlapBlockingTestByChannel(Location, FQuat::Identity, ECC_Pawn, Body, Params))
		{
			OutProblems.Add(FString::Printf(TEXT("%s steckt in einem Hindernis"), *Start.GetActorLabel()));
		}
		const FVector Lowest = Location - FVector(0.0, 0.0, Body.GetCapsuleHalfHeight() + MaxStartDropCm);
		if (!World.LineTraceTestByChannel(Location, Lowest, ECC_Pawn, Params))
		{
			OutProblems.Add(FString::Printf(TEXT("%s hat keinen Boden unter sich"), *Start.GetActorLabel()));
		}
	}
}

FVector USLMapTool::GetStartLocation()
{
	const double OutwardCm = FSLStreetDims::BlockWidthCm / 2.0 + FSLStreetDims::SidewalkWidthCm / 2.0;
	const double GroundCm = USLBlockTool::RoadAboveGroundCm + FSLStreetDims::CurbHeightCm;
	return FVector(0.0, OutwardCm, GroundCm + StartHalfHeightCm + StartGapCm);
}

bool USLMapTool::Fill(UWorld& World, FString& OutProblem)
{
	FSLTerrainMaps Maps;
	if (!USLHeightmapTool::LoadPrototypeMaps(Maps, OutProblem) || USLHeightmapTool::Import(World, Maps, FSLTerrainSpec(), OutProblem) == nullptr)
	{
		return false;
	}
	BuildLandscapeNanite(World);

	const TArray<const USLBuildingDef*> Buildings = USLBlockTool::LoadBuildings();
	if (Buildings.IsEmpty())
	{
		OutProblem = FString::Printf(TEXT("Gebaeude fehlen. %s"), RunAssetScript);
		return false;
	}
	int32 PuddleTileCount = 0;
	int32 LampCount = 0;
	return USLBlockTool::Build(World, USLBlockTool::GetPrototypeCenter(), Buildings, OutProblem) != nullptr && AddLightAndStart(World, OutProblem)
		&& USLPuddleTool::Build(World, PuddleTileCount, OutProblem) && USLLampTool::BuildFromAssets(World, LampCount, OutProblem);
}

bool USLMapTool::FillWorld(UWorld& World, const USLStreamingSettings& Streaming, FString& OutProblem)
{
	const USLRoadPlan* const Plan = USLRoadPlan::Load();
	const FSLTerrainSpec Spec = USLHeightmapTool::GetWorldSpec();
	FSLTerrainMaps Maps;
	OutProblem = TEXT("Der Strassenplan in SourceData/011_Strassennetz ist nicht lesbar, Gruende stehen darueber");
	if (Plan == nullptr || !USLHeightmapTool::LoadWorldMaps(Maps, OutProblem))
	{
		return false;
	}
	const ASLRoadNetwork* const Network = USLRoadTool::Build(World, *Plan, OutProblem);
	if (Network == nullptr)
	{
		return false;
	}

	// Das Gelände richtet sich nach den Straßen, deshalb kommt es danach.
	FSLRoadTerrain::FitMaps(Maps, Spec, Network->GetRoads(), Network->GetJunctions(), USLRoadGraphSubsystem::LoadSettings());
	ALandscape* const Landscape = USLHeightmapTool::Import(World, Maps, Spec, OutProblem);
	if (Landscape == nullptr)
	{
		return false;
	}
	Landscape->SetActorLabel(TEXT("Landscape_Veyara"));
	// Erst teilen, dann rechnen: Die Nanite-Daten gehören zu den Stücken.
	if (!FSLPartitionSetup::SplitLandscape(World, *Landscape, Streaming, OutProblem))
	{
		return false;
	}
	BuildLandscapeNanite(World);

	// Pflanzen zuletzt: Sie sparen Straßen und Gebäude aus. Die Pfützen brauchen beides fertig.
	int32 PuddleTileCount = 0;
	int32 LampCount = 0;
	if (!USLRoadTool::PlaceBlocks(World, *Plan, OutProblem) || !AddLightAndStart(World, OutProblem) || !USLPuddleTool::Build(World, PuddleTileCount, OutProblem)
		|| !USLLampTool::BuildFromAssets(World, LampCount, OutProblem) || !USLVegetationTool::Place(World, OutProblem))
	{
		return false;
	}
	USLLaneBuilder::RequestRebuild();
	return true;
}

bool USLMapTool::AddLightAndStart(UWorld& World, FString& OutProblem)
{
	UClass* const SkyRigClass = FSLLightAssets::LoadSkyRigClass();
	if (SkyRigClass == nullptr)
	{
		OutProblem = FString::Printf(TEXT("BP_SkyRig fehlt. %s"), RunAssetScript);
		return false;
	}
	if (!USLLightTool::SetUp(World, *SkyRigClass, OutProblem))
	{
		return false;
	}
	if (!AddPlayerStart(World))
	{
		OutProblem = TEXT("Der Editor legt keinen PlayerStart an");
		return false;
	}
	return true;
}

bool USLMapTool::Create(FString& OutProblem)
{
	return CreateNew(MapPackageName, /*bPartitioned*/ true, [](UWorld& World, FString& OutFillProblem)
	{
		// In M1 ist die Karte vollständig geladen, L_Veyara lädt nach (Master 3.1).
		World.GetWorldPartition()->SetEnableStreaming(false);
		return Fill(World, OutFillProblem);
	}, OutProblem);
}

bool USLMapTool::CreateWorld(FString& OutProblem)
{
	return CreateNew(WorldPackageName, /*bPartitioned*/ true, [](UWorld& World, FString& OutFillProblem)
	{
		const USLStreamingSettings* const Settings = FSLPartitionAssets::LoadSettings();
		const TArray<UHLODLayer*> Models = Settings != nullptr ? FSLPartitionAssets::LoadDistanceModels(*Settings) : TArray<UHLODLayer*>();
		const TArray<UDataLayerAsset*> DataLayers = FSLPartitionAssets::LoadDataLayers();
		if (Models.IsEmpty() || DataLayers.IsEmpty())
		{
			OutFillProblem = FString::Printf(TEXT("Assets von Modul 010 fehlen. %s"), RunAssetScript);
			return false;
		}
		if (!FSLPartitionSetup::ApplyGrids(World, *Settings, Models, OutFillProblem) || !FSLPartitionSetup::AddDataLayers(World, DataLayers, OutFillProblem)
			|| !FillWorld(World, *Settings, OutFillProblem))
		{
			return false;
		}
		FSLPartitionSetup::AssignActors(World, *Settings);
		return true;
	}, OutProblem);
}

bool USLMapTool::CreateNew(const TCHAR* PackageName, bool bPartitioned, TFunctionRef<bool(UWorld&, FString&)> FillMap, FString& OutProblem)
{
	if (FSLAssetWriter::Exists(PackageName))
	{
		OutProblem = FString::Printf(TEXT("%s gibt es schon, sie bleibt unveraendert"), PackageName);
		return false;
	}
	if (GEditor == nullptr || GEditor->PlayWorld != nullptr)
	{
		OutProblem = TEXT("Nur im Editor und bei beendetem Spieltest moeglich");
		return false;
	}

	// Mit Rückfrage, falls in der geöffneten Karte noch ungespeicherte Arbeit steckt.
	const TWeakObjectPtr<UWorld> OldWorld = GEditor->GetEditorWorldContext().World();
	GEditor->CreateNewMapForEditing(/*bPromptUserToSave*/ !FApp::IsUnattended(), bPartitioned);
	UWorld* const World = GEditor->GetEditorWorldContext().World();
	if (World == nullptr || OldWorld == World || World->IsPartitionedWorld() != bPartitioned)
	{
		OutProblem = TEXT("Der Editor hat keine neue Karte geoeffnet");
		return false;
	}
	if (!FillMap(*World, OutProblem))
	{
		return false;
	}
	if (!UEditorLoadingAndSavingUtils::SaveMap(World, PackageName))
	{
		OutProblem = FString::Printf(TEXT("%s ist nicht speicherbar. Schreibrechte und freien Speicherplatz pruefen"), PackageName);
		return false;
	}
	return true;
}

void USLMapTool::RunCommand(const TCHAR* PackageName, const TArray<FString>& Arguments, TFunctionRef<bool(FString&)> CreateMap)
{
	const double StartTimeSec = FPlatformTime::Seconds();
	FString Problem;
	const bool bCreated = CreateMap(Problem);
	if (bCreated)
	{
		UE_LOG(LogSLEditor, Display, TEXT("Karte angelegt: %s, Dauer %.1f s"), PackageName, FPlatformTime::Seconds() - StartTimeSec);
	}
	else
	{
		UE_LOG(LogSLEditor, Error, TEXT("Karte nicht angelegt: %s"), *Problem);
	}
	if (Arguments.Contains(TEXT("Quit")))
	{
		FPlatformMisc::RequestExitWithStatus(/*Force*/ false, bCreated ? 0 : 1, PackageName);
	}
}

TArray<FString> USLMapTool::FindProblems(UWorld& World)
{
	TArray<FString> Problems;
	const UWorldPartition* const Partition = World.GetWorldPartition();
	if (Partition == nullptr)
	{
		Problems.Add(TEXT("Die Karte hat kein World Partition"));
	}
	else if (Partition->IsStreamingEnabled())
	{
		Problems.Add(TEXT("In M1 muss die Karte ganz geladen sein. World Settings > World Partition Setup > Enable Streaming ausschalten"));
	}

	CheckCount<ALandscape>(World, TEXT("Gelaende"), 1, Problems);
	CheckCount<ASLStreetBlock>(World, TEXT("Strassenblock"), 1, Problems);
	CheckCount<ASLBuilding>(World, TEXT("Gebaeude"), USLBlockTool::BuildingCount, Problems);
	CheckCount<ASLSkyRig>(World, TEXT("BP_SkyRig"), 1, Problems);
	CheckCount<ASLPostProcessBase>(World, TEXT("PostProcessBase"), 1, Problems);
	CheckCount<APlayerStart>(World, TEXT("PlayerStart"), 1, Problems);
	for (const FString& Name : USLLightTool::FindForeignLights(World))
	{
		Problems.Add(FString::Printf(TEXT("Fremdes Licht: %s"), *Name));
	}
	for (TActorIterator<APlayerStart> It(&World); It; ++It)
	{
		CheckPlayerStart(World, **It, Problems);
	}
	return Problems;
}
