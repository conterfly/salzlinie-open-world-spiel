#include "SLRoadPiece.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "SLLaneBuilder.h"
#include "SLLog.h"
#include "SLRoadGraphSubsystem.h"
#include "SLRoadMeshBuilder.h"
#include "SLRoadNetwork.h"
#include "SLRoadSettings.h"
#if WITH_EDITOR
#include "ZoneShapeComponent.h"
#endif

namespace
{
#if WITH_EDITOR
	/** So lange muss Ruhe sein, bevor der Neubau beginnt. */
	constexpr float SettleSec = 0.25f;

	/** Nur Karten im Editor, keine Vorschau und kein Spieltest. */
	bool IsEditedWorld(const UWorld* World)
	{
		return World != nullptr && World->WorldType == EWorldType::Editor;
	}
#endif

	UStaticMeshComponent* MakePart(AActor& Owner, const TCHAR* Name)
	{
		UStaticMeshComponent* const Part = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetupAttachment(Owner.GetRootComponent());
		Part->SetMobility(EComponentMobility::Static);
		Part->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		return Part;
	}
}

ASLRoadPiece::ASLRoadPiece()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);
	Roadway = MakePart(*this, TEXT("Roadway"));
	Edges = MakePart(*this, TEXT("Edges"));
}

void ASLRoadPiece::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
#if WITH_EDITOR
	if (!IsEditedWorld(GetWorld()) || IsUpToDate(USLRoadGraphSubsystem::LoadSettings()))
	{
		return;
	}
	FTSTicker::RemoveTicker(PendingRebuild);
	PendingRebuild = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(this, [this](float)
	{
		Rebuild(/*bForce*/ false);
		return false;
	}), SettleSec);
#endif
}

void ASLRoadPiece::Destroyed()
{
#if WITH_EDITOR
	FTSTicker::RemoveTicker(PendingRebuild);
	if (IsEditedWorld(GetWorld()))
	{
		if (ASLRoadNetwork* const Network = ASLRoadNetwork::Find(*GetWorld()))
		{
			Network->Remove(GetActorGuid());
		}
	}
#endif
	Super::Destroyed();
}

#if WITH_EDITOR
bool ASLRoadPiece::IsUpToDate(const USLRoadSettings& Settings) const
{
	// Eine Kopie zeigt noch auf das Mesh des Originals.
	const UStaticMesh* const Mesh = Roadway->GetStaticMesh();
	const ASLRoadNetwork* const Network = ASLRoadNetwork::Find(*GetWorld());
	const uint32 Key = MakeKey(Settings);
	return BuiltKey == Key && Mesh != nullptr && Mesh->GetOuter() == this && Network != nullptr && Network->Contains(GetActorGuid(), Key);
}

void ASLRoadPiece::Rebuild(bool bForce)
{
	FTSTicker::RemoveTicker(PendingRebuild);
	const USLRoadSettings& Settings = USLRoadGraphSubsystem::LoadSettings();
	if (!IsEditedWorld(GetWorld()) || (!bForce && IsUpToDate(Settings)))
	{
		return;
	}
	ASLRoadNetwork* const Network = ASLRoadNetwork::FindOrCreate(*GetWorld());
	if (Network == nullptr)
	{
		UE_LOG(LogSLWorld, Error, TEXT("%s: Der Editor legt kein Strassennetz an"), *GetActorLabel());
		return;
	}
	const ASLRoadNetwork::FBatch Batch(*Network);
	Modify();
	BuiltKey = Build(*Network, Settings);
}

void ASLRoadPiece::WriteMeshes(const FSLRoadMesh& RoadwayMesh, const FSLRoadMesh& EdgeMesh, FName Surface, const USLRoadSettings& Settings)
{
	WriteMesh(*Roadway, RoadwayMesh, Surface, Settings);
	WriteMesh(*Edges, EdgeMesh, USLRoadMeshBuilder::SidewalkSlot, Settings);
}

void ASLRoadPiece::WriteMesh(UStaticMeshComponent& Component, const FSLRoadMesh& Mesh, FName Surface, const USLRoadSettings& Settings)
{
	Component.Modify();
	if (Mesh.Triangles.IsEmpty())
	{
		Component.SetStaticMesh(nullptr);
		return;
	}
	UStaticMesh* Target = Component.GetStaticMesh();
	if (Target == nullptr || Target->GetOuter() != this)
	{
		// Liegt im Paket des Actors und lädt mit ihm.
		Target = NewObject<UStaticMesh>(this, MakeUniqueObjectName(this, UStaticMesh::StaticClass(), Component.GetFName()));
	}
	USLRoadMeshBuilder::Write(*Target, Mesh, GetActorTransform(), Settings);
	Component.SetStaticMesh(Target);
	Component.SetPhysMaterialOverride(Settings.FindPhysicalMaterial(Surface));
	Component.RecreatePhysicsState();
	Component.MarkRenderStateDirty();
}

void ASLRoadPiece::WriteLanes(TConstArrayView<TArray<FVector>> Lines, FName ZoneProfile, const FSLRoadRules& Rules)
{
	TArray<UZoneShapeComponent*> Shapes;
	GetComponents(Shapes);
	while (Shapes.Num() > Lines.Num())
	{
		Shapes.Pop()->DestroyComponent();
	}
	while (Shapes.Num() < Lines.Num())
	{
		UZoneShapeComponent* const Shape = NewObject<UZoneShapeComponent>(this, MakeUniqueObjectName(this, UZoneShapeComponent::StaticClass(), TEXT("Lanes")), RF_Transactional);
		Shape->SetupAttachment(GetRootComponent());
		AddInstanceComponent(Shape);
		Shape->RegisterComponent();
		Shapes.Add(Shape);
	}
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		Shapes[Index]->Modify();
		USLLaneBuilder::Write(*Shapes[Index], Lines[Index], ZoneProfile, Rules);
	}
}
#endif
