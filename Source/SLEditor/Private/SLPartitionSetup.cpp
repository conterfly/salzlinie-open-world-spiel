#include "SLPartitionSetup.h"

#include "DataLayer/DataLayerEditorSubsystem.h"
#include "Editor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Grid/PCGPartitionActor.h"
#include "HAL/IConsoleManager.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeStreamingProxy.h"
#include "LandscapeSubsystem.h"
#include "SLLog.h"
#include "SLPartitionAssets.h"
#include "SLStreamingSettings.h"
#include "UObject/UnrealType.h"
#include "WorldPartition/DataLayer/DataLayerAsset.h"
#include "WorldPartition/DataLayer/DataLayerInstance.h"
#include "WorldPartition/DataLayer/DataLayerManager.h"
#include "WorldPartition/DataLayer/WorldDataLayers.h"
#include "WorldPartition/HLOD/HLODLayer.h"
#include "WorldPartition/RuntimeHashSet/RuntimePartitionLHGrid.h"
#include "WorldPartition/RuntimeHashSet/WorldPartitionRuntimeHashSet.h"
#include "WorldPartition/WorldPartition.h"

namespace
{
	/** Die Engine hält die Raster privat, im Editor stehen sie unter World Settings > World Partition Setup. [PRÜFEN: Namen in 5.9] */
	TArray<FRuntimePartitionDesc>* FindPartitions(const UWorld& World, FString& OutProblem)
	{
		const UWorldPartition* const Partition = World.GetWorldPartition();
		UWorldPartitionRuntimeHashSet* const Hash = Partition != nullptr ? Cast<UWorldPartitionRuntimeHashSet>(Partition->RuntimeHash) : nullptr;
		const FArrayProperty* const Property = CastField<FArrayProperty>(UWorldPartitionRuntimeHashSet::StaticClass()->FindPropertyByName(TEXT("RuntimePartitions")));
		if (Hash == nullptr)
		{
			OutProblem = TEXT("Die Karte hat kein World Partition mit Runtime Partitions. Neu anlegen: File > New Level > Open World");
			return nullptr;
		}
		const FStructProperty* const Inner = Property != nullptr ? CastField<FStructProperty>(Property->Inner) : nullptr;
		if (Inner == nullptr || Inner->Struct->GetFName() != TEXT("RuntimePartitionDesc"))
		{
			OutProblem = TEXT("Diese Engine speichert die Raster anders. Bitte melden");
			return nullptr;
		}
		return Property->ContainerPtrToValuePtr<TArray<FRuntimePartitionDesc>>(Hash);
	}

	const FUInt32Property* FindCellSizeProperty()
	{
		return CastField<FUInt32Property>(URuntimePartitionLHGrid::StaticClass()->FindPropertyByName(TEXT("CellSize")));
	}

	/** Ein Raster aus Quadraten ohne Rücksicht auf die Höhe. */
	URuntimePartitionLHGrid& MakePartition(UObject& Outer, FName Name, int32 CellSizeCm, int32 LoadingRangeCm)
	{
		URuntimePartitionLHGrid* const Partition = NewObject<URuntimePartitionLHGrid>(&Outer);
		Partition->SetDefaultValues();
		Partition->Name = Name;
		Partition->LoadingRange = LoadingRangeCm;
		FindCellSizeProperty()->SetPropertyValue_InContainer(Partition, static_cast<uint32>(CellSizeCm));
		return *Partition;
	}

	void CheckPartition(const URuntimePartition* Partition, const TCHAR* Name, int32 CellSizeCm, int32 LoadingRangeCm, TArray<FString>& OutProblems)
	{
		const URuntimePartitionLHGrid* const Grid = Cast<URuntimePartitionLHGrid>(Partition);
		if (Grid == nullptr)
		{
			OutProblems.Add(FString::Printf(TEXT("Raster %s fehlt in der Karte"), Name));
		}
		else if (static_cast<int32>(Grid->GetCellSize()) != CellSizeCm || Grid->LoadingRange != LoadingRangeCm)
		{
			OutProblems.Add(FString::Printf(TEXT("Raster %s: Zellen %.0f m und Ladeentfernung %.0f m, in DA_StreamingSettings stehen %.0f m und %.0f m"),
				Name, Grid->GetCellSize() / 100.0, Grid->LoadingRange / 100.0, CellSizeCm / 100.0, LoadingRangeCm / 100.0));
		}
	}

	void RunApplyGrids(UWorld* World)
	{
		if (World == nullptr || World->WorldType != EWorldType::Editor)
		{
			UE_LOG(LogSLEditor, Error, TEXT("Nur im Editor und bei beendetem Spieltest moeglich"));
			return;
		}
		const USLStreamingSettings* const Settings = FSLPartitionAssets::LoadSettings();
		const TArray<UHLODLayer*> Models = Settings != nullptr ? FSLPartitionAssets::LoadDistanceModels(*Settings) : TArray<UHLODLayer*>();
		FString Problem = TEXT("Assets fehlen. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren");
		if (Models.IsEmpty() || !FSLPartitionSetup::ApplyGrids(*World, *Settings, Models, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Raster nicht gesetzt: %s"), *Problem);
			return;
		}
		const int32 ChangedCount = FSLPartitionSetup::AssignActors(*World, *Settings);
		UE_LOG(LogSLEditor, Display, TEXT("Raster gesetzt, %d Actors zugeordnet. Jetzt File > Save All"), ChangedCount);
	}

	const FAutoConsoleCommandWithWorld ApplyGridsCommand(
		TEXT("sl.Map.ApplyGrids"),
		TEXT("Setzt die Raster aus DA_StreamingSettings in der geoeffneten Karte und ordnet Actors ohne Raster zu"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunApplyGrids));
}

bool FSLPartitionSetup::ApplyGrids(UWorld& World, const USLStreamingSettings& Settings, TConstArrayView<UHLODLayer*> DistanceModels, FString& OutProblem)
{
	TArray<FRuntimePartitionDesc>* const Partitions = FindPartitions(World, OutProblem);
	if (Partitions == nullptr)
	{
		return false;
	}
	if (FindCellSizeProperty() == nullptr || DistanceModels.Num() != Settings.DistanceModels.Num())
	{
		OutProblem = TEXT("Raster oder Fernmodelle passen nicht zu DA_StreamingSettings");
		return false;
	}

	UWorldPartition& Partition = *World.GetWorldPartition();
	UWorldPartitionRuntimeHash& Hash = *Partition.RuntimeHash;
	Partition.Modify();
	Hash.Modify();
	Partition.SetDefaultHLODLayer(DistanceModels[0]);
	Partition.SetEnableStreaming(true);

	Partitions->Reset();
	for (const FSLStreamingGrid& Grid : Settings.Grids)
	{
		FRuntimePartitionDesc& Desc = Partitions->AddDefaulted_GetRef();
		Desc.Name = Grid.Name;
		Desc.MainLayer = &MakePartition(Hash, Grid.Name, Grid.CellSizeCm, Grid.LoadingRangeCm);
		for (int32 Index = 0; Grid.bHasDistanceModel && Index < DistanceModels.Num(); ++Index)
		{
			const FSLDistanceModel& Model = Settings.DistanceModels[Index];
			FRuntimePartitionHLODSetup& Setup = Desc.HLODSetups.AddDefaulted_GetRef();
			Setup.Name = Model.LayerName;
			Setup.RowDisplayName = Model.LayerName;
			Setup.HLODLayers.Add(DistanceModels[Index]);
			Setup.PartitionLayer = &MakePartition(Hash, Model.LayerName, Model.CellSizeCm, Model.LoadingRangeCm);
			Setup.PartitionLayer->bClientOnlyVisible = true;
			Setup.PartitionLayer->HLODIndex = Index;
		}
	}
	World.MarkPackageDirty();
	return true;
}

bool FSLPartitionSetup::AddDataLayers(UWorld& World, TConstArrayView<UDataLayerAsset*> Layers, FString& OutProblem)
{
	UDataLayerEditorSubsystem* const Subsystem = UDataLayerEditorSubsystem::Get();
	const UDataLayerManager* const Manager = UDataLayerManager::GetDataLayerManager(&World);
	if (Subsystem == nullptr || Manager == nullptr)
	{
		OutProblem = TEXT("Diese Karte kennt keine Data Layer");
		return false;
	}
	for (UDataLayerAsset* const Layer : Layers)
	{
		if (Manager->GetDataLayerInstanceFromAsset(Layer) != nullptr)
		{
			continue;
		}
		FDataLayerCreationParameters Parameters;
		Parameters.DataLayerAsset = Layer;
		Parameters.WorldDataLayers = World.GetWorldDataLayers();
		UDataLayerInstance* const Instance = Subsystem->CreateDataLayerInstance(Parameters);
		if (Instance == nullptr)
		{
			OutProblem = FString::Printf(TEXT("%s ist nicht eintragbar"), *Layer->GetName());
			return false;
		}
		const bool bNight = Layer->GetName() == FSLPartitionAssets::GetDataLayerNames()[0];
		Instance->SetInitialRuntimeState(bNight ? EDataLayerRuntimeState::Unloaded : EDataLayerRuntimeState::Activated);
	}
	return true;
}

bool FSLPartitionSetup::SplitsItself(const UClass& Class)
{
	return Class.IsChildOf<ALandscapeProxy>() || Class.IsChildOf<APCGPartitionActor>();
}

int32 FSLPartitionSetup::AssignActors(UWorld& World, const USLStreamingSettings& Settings)
{
	int32 ChangedCount = 0;
	for (TActorIterator<AActor> It(&World); It; ++It)
	{
		AActor& Actor = **It;
		if (!Actor.GetIsSpatiallyLoaded() || !Actor.IsPackageExternal() || !Actor.GetRuntimeGrid().IsNone() || SplitsItself(*Actor.GetClass()))
		{
			continue;
		}
		// Was angehängt ist, lädt zusammen mit seinem Träger und braucht dessen Raster, z. B. Ampeln an einer Kreuzung.
		const AActor* Carrier = &Actor;
		while (Carrier->GetAttachParentActor() != nullptr)
		{
			Carrier = Carrier->GetAttachParentActor();
		}
		FBox Bounds(ForceInit);
		FBox EditorBounds(ForceInit);
		Carrier->GetStreamingBounds(Bounds, EditorBounds);
		const FSLStreamingGrid& Grid = Settings.FindGridForSize(GetSizeCm(Bounds));
		Actor.Modify();
		Actor.SetRuntimeGrid(Carrier->GetRuntimeGrid().IsNone() ? Grid.Name : Carrier->GetRuntimeGrid());
		// Kleines schaltet sein Fernmodell selbst ab.
		Actor.bEnableAutoLODGeneration = Actor.bEnableAutoLODGeneration && Grid.bHasDistanceModel;
		++ChangedCount;
	}
	return ChangedCount;
}

bool FSLPartitionSetup::SplitLandscape(UWorld& World, ALandscape& Landscape, const USLStreamingSettings& Settings, FString& OutProblem)
{
	ULandscapeInfo* const Info = Landscape.GetLandscapeInfo();
	ULandscapeSubsystem* const Subsystem = World.GetSubsystem<ULandscapeSubsystem>();
	if (Info == nullptr || Subsystem == nullptr || Settings.Grids.IsEmpty())
	{
		OutProblem = TEXT("Das Gelaende ist nicht teilbar");
		return false;
	}
	const double ComponentCm = Landscape.ComponentSizeQuads * Landscape.GetActorScale3D().X;
	const int32 ComponentCount = FMath::Max(1, FMath::FloorToInt32(Settings.Grids[0].CellSizeCm / ComponentCm));
	Subsystem->ChangeGridSize(Info, static_cast<uint32>(ComponentCount));

	if (!TActorIterator<ALandscapeStreamingProxy>(&World))
	{
		// [PRÜFEN: ChangeGridSize in 5.9] Ohne Teile bliebe das Gelände am Stück geladen.
		OutProblem = TEXT("Die Engine hat das Gelaende nicht geteilt. Von Hand: Landscape Mode > Manage > Resize/Grid");
		return false;
	}
	return true;
}

TArray<FString> FSLPartitionSetup::FindProblems(const UWorld& World, const USLStreamingSettings& Settings)
{
	TArray<FString> Problems;
	FString Problem;
	const TArray<FRuntimePartitionDesc>* const Partitions = FindPartitions(World, Problem);
	if (Partitions == nullptr)
	{
		Problems.Add(Problem);
		return Problems;
	}
	if (!World.GetWorldPartition()->IsStreamingEnabled())
	{
		Problems.Add(TEXT("Das Nachladen ist aus. World Settings > World Partition Setup > Enable Streaming"));
	}
	if (Partitions->Num() != Settings.Grids.Num())
	{
		Problems.Add(FString::Printf(TEXT("%d Raster in der Karte, erwartet %d"), Partitions->Num(), Settings.Grids.Num()));
	}
	for (const FSLStreamingGrid& Grid : Settings.Grids)
	{
		const FRuntimePartitionDesc* const Desc = Partitions->FindByPredicate([&Grid](const FRuntimePartitionDesc& Entry) { return Entry.Name == Grid.Name; });
		CheckPartition(Desc != nullptr ? Desc->MainLayer.Get() : nullptr, *Grid.Name.ToString(), Grid.CellSizeCm, Grid.LoadingRangeCm, Problems);
		for (int32 Index = 0; Desc != nullptr && Grid.bHasDistanceModel && Index < Settings.DistanceModels.Num(); ++Index)
		{
			const FSLDistanceModel& Model = Settings.DistanceModels[Index];
			const FString Name = FString::Printf(TEXT("%s:%s"), *Grid.Name.ToString(), *Model.LayerName.ToString());
			const URuntimePartition* const Layer = Desc->HLODSetups.IsValidIndex(Index) ? Desc->HLODSetups[Index].PartitionLayer.Get() : nullptr;
			CheckPartition(Layer, *Name, Model.CellSizeCm, Model.LoadingRangeCm, Problems);
		}
	}
	return Problems;
}
