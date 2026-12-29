#include "SLTree.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "SLBushComponent.h"
#include "SLFoliageInteractionSubsystem.h"
#include "SLLog.h"
#include "SLVegetationDef.h"
#include "SLVegetationSettings.h"

ASLTree::ASLTree()
{
	PrimaryActorTick.bCanEverTick = false;
	Trunk = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Trunk"));
	Trunk->SetMobility(EComponentMobility::Static);
	Trunk->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	SetRootComponent(Trunk);

	ThinTrunk = CreateDefaultSubobject<USLBushComponent>(TEXT("ThinTrunk"));
	ThinTrunk->SetMobility(EComponentMobility::Static);
	ThinTrunk->SetupAttachment(Trunk);

#if WITH_EDITORONLY_DATA
	// Von Hand gesetzte Bäume liegen im Outliner beisammen, getrennt von den gestreuten.
	SetFolderPath(TEXT("Vegetation/Handgesetzt"));
#endif
}

void ASLTree::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Rebuild();
}

void ASLTree::SetSpecies(const USLVegetationDef* InSpecies)
{
	Species = InSpecies;
	Rebuild();
}

void ASLTree::SetVariant(ESLPlantHabit InHabit, int32 InVariantIndex)
{
	Habit = InHabit;
	VariantIndex = FMath::Max(InVariantIndex, 0);
	Rebuild();
}

bool ASLTree::StopsVehicles() const
{
	return Species != nullptr && Species->StopsVehicles(USLFoliageInteractionSubsystem::LoadSettings().StopTrunkCm);
}

void ASLTree::Rebuild()
{
	ThinTrunk->ClearInstances();
	if (Species != nullptr && Species->Layer != ESLPlantLayer::Tree)
	{
		UE_LOG(LogSLWorld, Warning, TEXT("%s: %s ist kein Baum"), *GetName(), *Species->GetName());
	}
	// Synchron ist hier richtig: läuft beim Bauen der Karte, im Spiel ist das Mesh mit dem Actor schon geladen.
	UStaticMesh* Mesh = nullptr;
	if (Species != nullptr && Species->Layer == ESLPlantLayer::Tree && !Species->GetMeshes(Habit).IsEmpty())
	{
		const TArray<TSoftObjectPtr<UStaticMesh>>& Meshes = Species->GetMeshes(Habit);
		Mesh = Meshes[VariantIndex % Meshes.Num()].LoadSynchronous();
	}
	const bool bStops = StopsVehicles();
	// Im laufenden Spiel verweigert die Engine einer festen Komponente ein neues Mesh, deshalb kurz lösen.
	const auto SetMesh = [](UStaticMeshComponent& Component, UStaticMesh* NewMesh)
	{
		Component.SetMobility(EComponentMobility::Movable);
		Component.SetStaticMesh(NewMesh);
		Component.SetMobility(EComponentMobility::Static);
	};
	SetMesh(*Trunk, bStops ? Mesh : nullptr);
	SetMesh(*ThinTrunk, bStops ? nullptr : Mesh);
	if (Mesh != nullptr && !bStops)
	{
		ThinTrunk->AddInstance(FTransform::Identity);
	}
}
