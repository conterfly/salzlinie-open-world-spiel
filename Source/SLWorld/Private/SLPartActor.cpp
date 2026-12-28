#include "SLPartActor.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "Perf/SLTimingScope.h"
#include "SLBuildingKit.h"
#include "SLLog.h"
#include "SLPartCatalog.h"
#include "SLWorldCsv.h"

namespace
{
	/** Würfel der Engine mit 1 m Kantenlänge, Pivot in der Mitte. */
	const TCHAR* const PlaceholderMesh = TEXT("/Engine/BasicShapes/Cube.Cube");
	constexpr double PlaceholderSizeCm = 100.0;

	constexpr int32 DataCount = static_cast<int32>(ESLPartData::Count);

	/** Streckt den Würfel auf die Grundform des Teils. */
	FTransform MakePlaceholderTransform(const FBox& Box)
	{
		// Flache Teile brauchen eine Mindestdicke, sonst fehlt ihnen die Kollision.
		return FTransform(FRotator::ZeroRotator, Box.GetCenter(), (Box.GetSize() / PlaceholderSizeCm).ComponentMax(FVector(0.01)));
	}
}

ASLPartActor::ASLPartActor()
{
	PrimaryActorTick.bCanEverTick = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	GetRootComponent()->SetMobility(EComponentMobility::Static);
}

const USLBuildingKit* ASLPartActor::LoadKit() const
{
	const USLBuildingKit* Kit = nullptr;
	if (!KitAsset.IsNull() && FPackageName::DoesPackageExist(KitAsset.GetLongPackageName()))
	{
		// Synchron ist hier richtig: OnConstruction läuft im Editor, im Spiel liegen die Teile fertig in der Karte.
		Kit = KitAsset.LoadSynchronous();
	}
	if (Kit == nullptr)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("DA_BuildingKit fehlt (%s), %s besteht aus Platzhaltern. Tools/CreateAssets.ps1 legt es an"), *KitAsset.ToString(), *GetName());
	}
	return Kit;
}

void ASLPartActor::BuildParts(const TArray<FSLPlacedPart>& Parts, const USLBuildingKit* Kit, const FLook& Look)
{
	SL_TIMING_SCOPE(SLWorld, BuildParts, Streaming);
	PartComponents.Reset();

	TMap<FName, TArray<const FSLPlacedPart*>> PartsByName;
	for (const FSLPlacedPart& Placed : Parts)
	{
		PartsByName.FindOrAdd(Placed.Part).Add(&Placed);
	}

	for (const TPair<FName, TArray<const FSLPlacedPart*>>& Group : PartsByName)
	{
		const TObjectPtr<UStaticMesh>* const Found = Kit != nullptr ? Kit->Meshes.Find(Group.Key) : nullptr;
		UStaticMesh* Mesh = Found != nullptr ? Found->Get() : nullptr;
		FTransform LocalTransform;
		if (Mesh == nullptr)
		{
			if (Kit != nullptr)
			{
				UE_LOG(LogSLWorld, Warning, TEXT("DA_BuildingKit hat kein Mesh fuer %s"), *Group.Key.ToString());
			}
			const FSLPartInfo* const Info = FSLPartCatalog::Find(Group.Key);
			if (Info == nullptr || Info->SizeCm.IsZero())
			{
				continue;
			}
			Mesh = LoadObject<UStaticMesh>(nullptr, PlaceholderMesh);
			LocalTransform = MakePlaceholderTransform(Info->GetBox());
		}
		if (!ensureMsgf(Mesh != nullptr, TEXT("%s fehlt in der Engine"), PlaceholderMesh))
		{
			return;
		}

		UInstancedStaticMeshComponent* const Component = AddPartComponent(Group.Key, *Mesh, Look);
		TArray<FTransform> Transforms;
		for (const FSLPlacedPart* const Placed : Group.Value)
		{
			Transforms.Add(LocalTransform * Placed->Transform);
		}
		Component->AddInstances(Transforms, /*bShouldReturnIndices*/ false);
		for (int32 Index = 0; Index < Group.Value.Num(); ++Index)
		{
			const FSLPlacedPart& Placed = *Group.Value[Index];
			float Data[DataCount];
			Data[static_cast<int32>(ESLPartData::RoomSeed)] = Placed.RoomSeed;
			Data[static_cast<int32>(ESLPartData::UvOffsetU)] = Placed.UvOffsetM.X;
			Data[static_cast<int32>(ESLPartData::UvOffsetV)] = Placed.UvOffsetM.Y;
			Data[static_cast<int32>(ESLPartData::ColorMix)] = Look.ColorMix01;
			Component->SetCustomData(Index, MakeArrayView(Data));
		}
		if (Kit != nullptr)
		{
			ApplyMaterials(*Component, *Kit, Look.Style);
		}
		// Erst jetzt registrieren, dann entstehen Bild und Kollision nur einmal.
		Component->RegisterComponent();
	}
}

UInstancedStaticMeshComponent* ASLPartActor::AddPartComponent(FName Part, UStaticMesh& Mesh, const FLook& Look)
{
	const FName Name = MakeUniqueObjectName(this, UInstancedStaticMeshComponent::StaticClass(), Part);
	UInstancedStaticMeshComponent* const Component = NewObject<UInstancedStaticMeshComponent>(this, Name);
	// Damit räumt der Editor die Teile vor dem nächsten OnConstruction selbst weg.
	Component->CreationMethod = EComponentCreationMethod::UserConstructionScript;
	Component->SetMobility(EComponentMobility::Static);
	Component->SetupAttachment(GetRootComponent());
	Component->SetStaticMesh(&Mesh);
	Component->SetNumCustomDataFloats(DataCount);
	Component->SetCollisionProfileName(Look.bCollision ? UCollisionProfile::BlockAll_ProfileName : UCollisionProfile::NoCollision_ProfileName);
	PartComponents.Add(Component);
	return Component;
}

void ASLPartActor::ApplyMaterials(UInstancedStaticMeshComponent& Component, const USLBuildingKit& Kit, ESLBuildingStyle Style)
{
	const TArray<FStaticMaterial>& Slots = Component.GetStaticMesh()->GetStaticMaterials();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		// Teile wie die Brandwand gibt es nur einmal, erst das Material macht sie zu Backstein, Putz oder Beton.
		const FName Name = FSLPartCatalog::GetMaterialName(Slots[Index].MaterialSlotName, Style);
		const TObjectPtr<UMaterialInterface>* const Material = Kit.Materials.Find(Name);
		if (Material != nullptr && *Material != nullptr)
		{
			Component.SetMaterial(Index, *Material);
		}
	}
}
