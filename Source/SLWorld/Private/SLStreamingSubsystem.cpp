#include "SLStreamingSubsystem.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/SLRoadGraph.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLLog.h"
#include "SLServices.h"
#include "SLStreamingPredictor.h"
#include "SLStreamingSettings.h"
#include "SLWorldCsv.h"
#include "Stats/Stats.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeCell.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"
#include "WorldPartition/WorldPartitionSubsystem.h"

namespace
{
	/** Näher beieinander gelten zwei Orte als derselbe. */
	constexpr double SamePlaceCm = 100.0;

	constexpr double MinPreloadRadiusCm = 100.0;

	/** Die Orte rücken in diesen Schritten weiter. Sonst sucht die Engine in jedem Bild alle Zellen neu. */
	constexpr double SourceStepCm = 500.0;

	FStreamingSourceShape MakeShape(const FVector& Offset, double RangeShare)
	{
		FStreamingSourceShape Shape;
		Shape.bUseGridLoadingRange = true;
		Shape.LoadingRangeScale = static_cast<float>(RangeShare);
		Shape.Location = Offset;
		return Shape;
	}

	void CountCell(const UWorldPartitionRuntimeCell& Cell, FSLCellCount& InOutCount)
	{
		if (!Cell.GetIsHLOD())
		{
			++InOutCount.Total;
			InOutCount.Loaded += Cell.GetCurrentState() == EWorldPartitionRuntimeCellState::Activated ? 1 : 0;
		}
	}
}

void USLStreamingSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettings();
	Predictor = NewObject<USLStreamingPredictor>(this);
	Predictor->Configure(*Settings);
	RegisterService();
}

void USLStreamingSubsystem::LoadSettings()
{
	if (!SettingsAsset.IsNull() && FPackageName::DoesPackageExist(SettingsAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: winziges Asset, wird vor dem ersten Frame gebraucht.
		Settings = SettingsAsset.LoadSynchronous();
	}
	if (Settings == nullptr || Settings->Grids.IsEmpty())
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_StreamingSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *SettingsAsset.ToString());
		Settings = GetDefault<USLStreamingSettings>();
	}
}

void USLStreamingSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();

	const UWorldPartition* const Partition = GetPartition();
	UWorldPartitionSubsystem* const Subsystem = InWorld.GetSubsystem<UWorldPartitionSubsystem>();
	bIsStreaming = Partition != nullptr && Partition->IsStreamingEnabled() && Subsystem != nullptr;
	if (bIsStreaming)
	{
		Subsystem->RegisterStreamingSourceProvider(this);
	}
}

void USLStreamingSubsystem::Deinitialize()
{
	const UWorld* const World = GetWorld();
	if (UWorldPartitionSubsystem* const Subsystem = World != nullptr ? World->GetSubsystem<UWorldPartitionSubsystem>() : nullptr; Subsystem != nullptr && bIsStreaming)
	{
		Subsystem->UnregisterStreamingSourceProvider(this);
	}
	bIsStreaming = false;
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLStreaming>(this);
	}
	Super::Deinitialize();
}

bool USLStreamingSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void USLStreamingSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLStreaming>(this);
	}
}

TStatId USLStreamingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(USLStreamingSubsystem, STATGROUP_Tickables);
}

const UWorldPartition* USLStreamingSubsystem::GetPartition() const
{
	const UWorld* const World = GetWorld();
	return World != nullptr ? World->GetWorldPartition() : nullptr;
}

void USLStreamingSubsystem::Tick(float DeltaTime)
{
	SL_TIMING_SCOPE(SLWorld, Predict, Streaming);
	Super::Tick(DeltaTime);

	const APlayerController* const Player = GetWorld()->GetFirstPlayerController();
	const AActor* const ViewTarget = Player != nullptr ? Player->GetViewTarget() : nullptr;
	if (ViewTarget != nullptr)
	{
		// Der Actor und nicht die Kamera: Die schwenkt beim Umsehen um ihn herum.
		ViewLocation = ViewTarget->GetActorLocation();
		Predictor->Track(ViewLocation, DeltaTime);
		Path = Predictor->PredictPath(*USLServices::Find<ISLRoadGraph>(this));
	}
	else
	{
		Path.Reset();
	}

	const double NowSec = FPlatformTime::Seconds();
	Preloads.RemoveAll([NowSec, this](const FPreload& Preload) { return NowSec - Preload.LastRequestSec > Settings->PreloadHoldSec; });
}

USLStreamingSubsystem::FPreload* USLStreamingSubsystem::FindPreload(const FVector& Location) const
{
	return Preloads.FindByPredicate([&Location](const FPreload& Preload)
	{
		return FVector::DistSquared2D(Preload.Location, Location) <= FMath::Square(SamePlaceCm);
	});
}

void USLStreamingSubsystem::RequestPreload(FVector Location, float RadiusCm)
{
	if (!bIsStreaming)
	{
		return;
	}
	if (!ensureMsgf(!Location.ContainsNaN() && FMath::IsFinite(RadiusCm), TEXT("RequestPreload mit einem ungueltigen Ort")))
	{
		return;
	}
	const double UsedRadiusCm = FMath::Clamp(static_cast<double>(RadiusCm), MinPreloadRadiusCm, Settings->MaxPreloadRadiusM * 100.0);
	const double NowSec = FPlatformTime::Seconds();
	if (FPreload* const Known = FindPreload(Location))
	{
		Known->RadiusCm = UsedRadiusCm;
		Known->LastRequestSec = NowSec;
		return;
	}
	if (Preloads.Num() >= Settings->MaxPreloadCount)
	{
		int32 OldestIndex = 0;
		for (int32 Index = 1; Index < Preloads.Num(); ++Index)
		{
			OldestIndex = Preloads[Index].LastRequestSec < Preloads[OldestIndex].LastRequestSec ? Index : OldestIndex;
		}
		UE_LOG(LogSLWorld, Verbose, TEXT("Zu viele Orte zum Vorladen, %s faellt weg"), *Preloads[OldestIndex].Location.ToCompactString());
		Preloads.RemoveAt(OldestIndex);
	}
	FPreload& Preload = Preloads.AddDefaulted_GetRef();
	Preload.Location = Location;
	Preload.RadiusCm = UsedRadiusCm;
	Preload.LastRequestSec = NowSec;
	Preload.Number = NextPreloadNumber++;
}

double USLStreamingSubsystem::GetRangeShare(const FSLStreamingGrid& Grid, double RadiusCm)
{
	return FMath::Min(1.0, RadiusCm / Grid.LoadingRangeCm);
}

bool USLStreamingSubsystem::IsReady(FVector Location) const
{
	if (!bIsStreaming)
	{
		return true;
	}
	SL_TIMING_SCOPE(SLWorld, IsReady, Streaming);
	double RadiusCm = Settings->ReadyRadiusM * 100.0;
	if (FPreload* const Preload = FindPreload(Location))
	{
		Preload->LastRequestSec = FPlatformTime::Seconds();
		RadiusCm = Preload->RadiusCm;
	}

	TArray<FWorldPartitionStreamingQuerySource> Queries;
	for (const FSLStreamingGrid& Grid : Settings->Grids)
	{
		FWorldPartitionStreamingQuerySource& Query = Queries.Emplace_GetRef(Location);
		Query.TargetGrids.Add(Grid.Name);
		Query.Shapes.Add(MakeShape(FVector::ZeroVector, GetRangeShare(Grid, RadiusCm)));
	}
	return GetWorld()->GetSubsystem<UWorldPartitionSubsystem>()->IsStreamingCompleted(EWorldPartitionRuntimeCellState::Activated, Queries, /*bExactState*/ false);
}

bool USLStreamingSubsystem::GetStreamingSources(TArray<FWorldPartitionStreamingSource>& StreamingSources) const
{
	const int32 OldCount = StreamingSources.Num();
	if (!Path.IsEmpty())
	{
		FWorldPartitionStreamingSource& Source = StreamingSources.AddDefaulted_GetRef();
		Source.Name = TEXT("SLPredict");
		Source.Location = ViewLocation.GridSnap(SourceStepCm);
		Source.bForce2D = true;
		for (const FVector& Place : Path)
		{
			Source.Shapes.Add(MakeShape(Place.GridSnap(SourceStepCm) - Source.Location, 1.0));
		}
	}
	for (const FPreload& Preload : Preloads)
	{
		for (const FSLStreamingGrid& Grid : Settings->Grids)
		{
			FWorldPartitionStreamingSource& Source = StreamingSources.AddDefaulted_GetRef();
			Source.Name = FName(Grid.Name, Preload.Number);
			Source.Location = Preload.Location;
			// Was die Figur gerade umgibt, hat Vorrang.
			Source.Priority = EStreamingSourcePriority::Low;
			Source.bForce2D = true;
			Source.TargetGrids.Add(Grid.Name);
			Source.Shapes.Add(MakeShape(FVector::ZeroVector, GetRangeShare(Grid, Preload.RadiusCm)));
		}
	}
	return StreamingSources.Num() > OldCount;
}

FSLCellCount USLStreamingSubsystem::CountCells(const FVector& Location, double RadiusCm) const
{
	FSLCellCount Count;
	const UWorldPartition* const Partition = GetPartition();
	if (!bIsStreaming || Partition->RuntimeHash == nullptr)
	{
		return Count;
	}
	for (const FSLStreamingGrid& Grid : Settings->Grids)
	{
		FWorldPartitionStreamingQuerySource Query(Location);
		Query.TargetGrids.Add(Grid.Name);
		Query.Shapes.Add(MakeShape(FVector::ZeroVector, GetRangeShare(Grid, RadiusCm)));
		Partition->RuntimeHash->ForEachStreamingCellsQuery(Query, [&Count](const UWorldPartitionRuntimeCell* Cell)
		{
			CountCell(*Cell, Count);
			return true;
		});
	}
	return Count;
}

FSLCellCount USLStreamingSubsystem::CountCells(FName GridName) const
{
	FSLCellCount Count;
	const UWorldPartition* const Partition = GetPartition();
	if (bIsStreaming && Partition->RuntimeHash != nullptr)
	{
		Partition->RuntimeHash->ForEachStreamingCells([&Count, GridName](const UWorldPartitionRuntimeCell* Cell)
		{
			if (Cell->RuntimeCellData->GridName == GridName)
			{
				CountCell(*Cell, Count);
			}
			return true;
		});
	}
	return Count;
}
