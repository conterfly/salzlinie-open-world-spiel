#include "SLRoadNetwork.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "SLLog.h"
#include "SLRoadGraph.h"
#include "SLRoadGraphBuilder.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadSettings.h"

ASLRoadNetwork::ASLRoadNetwork()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);
#if WITH_EDITORONLY_DATA
	bIsSpatiallyLoaded = false;
#endif
}

void ASLRoadNetwork::PostRegisterAllComponents()
{
	Super::PostRegisterAllComponents();
	if (!Data.Edges.IsEmpty())
	{
		Publish();
	}
}

void ASLRoadNetwork::Publish()
{
	UWorld* const World = GetWorld();
	USLRoadGraphSubsystem* const Subsystem = World != nullptr ? World->GetSubsystem<USLRoadGraphSubsystem>() : nullptr;
	if (Subsystem == nullptr)
	{
		return;
	}
	if (Data.Edges.IsEmpty())
	{
		Subsystem->SetGraph(nullptr);
		return;
	}
	// Im Spiel braucht der Actor seine Daten nicht mehr, im Editor speichert er sie noch.
	FSLRoadGraphData Graph = World->IsGameWorld() ? MoveTemp(Data) : Data;
	Subsystem->SetGraph(MakeShared<FSLRoadGraph>(MoveTemp(Graph)));
}

#if WITH_EDITOR
ASLRoadNetwork::FBatch::FBatch(ASLRoadNetwork& InNetwork)
	: Network(InNetwork)
{
	++Network.BatchDepth;
}

ASLRoadNetwork::FBatch::~FBatch()
{
	--Network.BatchDepth;
	if (Network.BatchDepth == 0 && Network.bIsDirty)
	{
		Network.Rebuild();
	}
}

ASLRoadNetwork* ASLRoadNetwork::Find(UWorld& World)
{
	const TActorIterator<ASLRoadNetwork> It(&World);
	return It ? *It : nullptr;
}

ASLRoadNetwork* ASLRoadNetwork::FindOrCreate(UWorld& World)
{
	if (ASLRoadNetwork* const Found = Find(World))
	{
		return Found;
	}
	ASLRoadNetwork* const Network = World.SpawnActor<ASLRoadNetwork>();
	if (Network != nullptr)
	{
		Network->SetActorLabel(TEXT("RoadNetwork"));
	}
	return Network;
}

void ASLRoadNetwork::Set(const FSLRoadRecord& Road)
{
	const FBatch Batch(*this);
	Modify();
	bIsDirty = true;
	if (FSLRoadRecord* const Known = Roads.FindByPredicate([&Road](const FSLRoadRecord& Entry) { return Entry.Id == Road.Id; }))
	{
		*Known = Road;
		return;
	}
	Roads.Add(Road);
}

void ASLRoadNetwork::Set(const FSLJunctionRecord& Junction)
{
	const FBatch Batch(*this);
	Modify();
	bIsDirty = true;
	if (FSLJunctionRecord* const Known = Junctions.FindByPredicate([&Junction](const FSLJunctionRecord& Entry) { return Entry.Id == Junction.Id; }))
	{
		*Known = Junction;
		return;
	}
	Junctions.Add(Junction);
}

void ASLRoadNetwork::Remove(const FGuid& Id)
{
	const FBatch Batch(*this);
	Modify();
	const int32 RemovedCount = Roads.RemoveAll([&Id](const FSLRoadRecord& Entry) { return Entry.Id == Id; })
		+ Junctions.RemoveAll([&Id](const FSLJunctionRecord& Entry) { return Entry.Id == Id; });
	bIsDirty |= RemovedCount > 0;
}

bool ASLRoadNetwork::Contains(const FGuid& Id, uint32 Key) const
{
	const FSLRoadRecord* const Road = Roads.FindByPredicate([&Id](const FSLRoadRecord& Entry) { return Entry.Id == Id; });
	if (Road != nullptr)
	{
		return Road->GetKey() == Key;
	}
	const FSLJunctionRecord* const Junction = Junctions.FindByPredicate([&Id](const FSLJunctionRecord& Entry) { return Entry.Id == Id; });
	return Junction != nullptr && Junction->GetKey() == Key;
}

TArray<FSLRoadSocket> ASLRoadNetwork::FindFreeSockets(const FVector& Location, double RadiusCm, const FGuid& ExceptOwner) const
{
	/** Anschlüsse liegen höchstens so weit von der Mitte ihrer Kreuzung. */
	constexpr double MaxArmCm = 10000.0;

	TArray<FSLRoadRecord> NearRoads;
	for (const FSLRoadRecord& Road : Roads)
	{
		const bool bIsNear = Road.Knots.Num() >= 2 && FMath::Min(FVector::Dist(Road.Knots[0].Position, Location), FVector::Dist(Road.Knots.Last().Position, Location)) <= RadiusCm;
		if (bIsNear && Road.Id != ExceptOwner)
		{
			NearRoads.Add(Road);
		}
	}
	TArray<FSLJunctionRecord> NearJunctions;
	for (const FSLJunctionRecord& Junction : Junctions)
	{
		if (Junction.Id != ExceptOwner && FVector::Dist(Junction.Position, Location) <= RadiusCm + MaxArmCm)
		{
			NearJunctions.Add(Junction);
		}
	}

	const FSLRoadRules Rules = USLRoadGraphSubsystem::LoadSettings().MakeRules();
	const TArray<FSLRoadSocket> Sockets = FSLRoadGraphBuilder::FindSockets(NearRoads, NearJunctions, Rules);
	return Sockets.FilterByPredicate([&](const FSLRoadSocket& Socket)
	{
		return FVector::Dist(Socket.Position, Location) <= RadiusCm
			&& !Sockets.ContainsByPredicate([&](const FSLRoadSocket& Other) { return Other.OwnerId != Socket.OwnerId && FSLRoadGraphBuilder::Fits(Socket, Other, Rules); });
	});
}

void ASLRoadNetwork::Rebuild()
{
	Modify();
	bIsDirty = false;
	// Offene Enden sind beim Zeichnen normal, sl.Road.Check nennt sie auf Wunsch.
	TArray<FString> Problems;
	Data = FSLRoadGraphBuilder::Build(Roads, Junctions, USLRoadGraphSubsystem::LoadSettings().MakeRules(), Problems);
	Publish();
}
#endif
