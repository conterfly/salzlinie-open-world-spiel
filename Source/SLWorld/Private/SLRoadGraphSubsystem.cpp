#include "SLRoadGraphSubsystem.h"

#include "Async/Async.h"
#include "Engine/World.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLLog.h"
#include "SLRoadGraph.h"
#include "SLRoadSettings.h"
#include "SLServices.h"
#include "SLWorldCsv.h"
#include "Tasks/Task.h"

void USLRoadGraphSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	RegisterService();
}

void USLRoadGraphSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	// Je nach Startweg (z. B. PIE) kennt die Welt ihre Spielinstanz in Initialize noch nicht.
	RegisterService();
}

void USLRoadGraphSubsystem::Deinitialize()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Unregister<ISLRoadGraph>(this);
	}
	Graph.Reset();
	Super::Deinitialize();
}

bool USLRoadGraphSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	// Im Editor rasten daran neue Straßen ein, und die Prüfungen laufen ohne Spielstart.
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::Editor;
}

void USLRoadGraphSubsystem::RegisterService()
{
	if (USLServices* const Services = USLServices::Get(this))
	{
		Services->Register<ISLRoadGraph>(this);
	}
}

const USLRoadSettings& USLRoadGraphSubsystem::LoadSettings()
{
	const TSoftObjectPtr<USLRoadSettings>& Asset = GetDefault<USLRoadGraphSubsystem>()->SettingsAsset;
	const USLRoadSettings* Settings = nullptr;
	if (!Asset.IsNull() && FPackageName::DoesPackageExist(Asset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: Nur der Editor braucht die Werte zum Bauen, im Spiel steckt alles fertig in der Karte.
		Settings = Asset.LoadSynchronous();
	}
	if (Settings == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_RoadSettings fehlt (%s), es gelten die Standardwerte. Tools/CreateAssets.ps1 legt es an"), *Asset.ToString());
		return *GetDefault<USLRoadSettings>();
	}
	return *Settings;
}

void USLRoadGraphSubsystem::SetGraph(TSharedPtr<const FSLRoadGraph> InGraph)
{
	Graph = MoveTemp(InGraph);
}

FSLLaneInfo USLRoadGraphSubsystem::GetNearestLane(FVector Location) const
{
	SL_TIMING_SCOPE(SLWorld, NearestLane, Gameplay);
	FSLLaneInfo Info;
	if (!Graph.IsValid())
	{
		return Info;
	}
	const FSLLanePlace Place = Graph->FindNearestLane(Location);
	if (Place.Lane != INDEX_NONE)
	{
		Info.LaneId = Place.Lane;
		Info.Position = Place.Position;
		Info.Direction = Place.Direction;
		Info.SpeedLimitKmh = Graph->GetData().Lanes[Place.Lane].SpeedKmh;
	}
	return Info;
}

TArray<FVector> USLRoadGraphSubsystem::FindRoute(FVector From, FVector To) const
{
	SL_TIMING_SCOPE(SLWorld, FindRoute, Gameplay);
	return Graph.IsValid() ? Graph->FindRoute(From, To).Points : TArray<FVector>();
}

void USLRoadGraphSubsystem::RequestRoute(FVector From, FVector To, TFunction<void(TArray<FVector>)> OnReady) const
{
	if (!Graph.IsValid())
	{
		OnReady(TArray<FVector>());
		return;
	}
	UE::Tasks::Launch(UE_SOURCE_LOCATION, [WeakThis = TWeakObjectPtr<const USLRoadGraphSubsystem>(this), Roads = Graph, From, To, OnReady = MoveTemp(OnReady)]() mutable
	{
		TArray<FVector> Points = Roads->FindRoute(From, To).Points;
		AsyncTask(ENamedThreads::GameThread, [WeakThis, Points = MoveTemp(Points), OnReady = MoveTemp(OnReady)]() mutable
		{
			// Nach einem Kartenwechsel gibt es niemanden mehr, der auf den Weg wartet.
			if (WeakThis.IsValid())
			{
				OnReady(MoveTemp(Points));
			}
		});
	});
}

ESLSignal USLRoadGraphSubsystem::GetSignal(const FGuid& JunctionId, int32 Arm) const
{
	return Graph.IsValid() ? Graph->GetSignal(Graph->FindNode(JunctionId), Arm, GetWorld()->GetTimeSeconds()) : ESLSignal::None;
}

double USLRoadGraphSubsystem::GetTimeToChangeSec(const FGuid& JunctionId) const
{
	return Graph.IsValid() ? Graph->GetTimeToChangeSec(Graph->FindNode(JunctionId), GetWorld()->GetTimeSeconds()) : 0.0;
}
