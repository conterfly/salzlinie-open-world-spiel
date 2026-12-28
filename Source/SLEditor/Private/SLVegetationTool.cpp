#include "SLVegetationTool.h"

#include "ActorFactories/ActorFactory.h"
#include "Builders/CubeBuilder.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Grid/PCGLandscapeCache.h"
#include "HAL/IConsoleManager.h"
#include "Helpers/PCGHelpers.h"
#include "LandscapeProxy.h"
#include "PCGComponent.h"
#include "PCGGraph.h"
#include "PCGVolume.h"
#include "PCGWorldActor.h"
#include "SLLog.h"
#include "SLVegetationAssets.h"

namespace
{
	/** Luft über und unter dem Gelände: hohe Bäume, Brücken und spätere Änderungen am Boden. */
	constexpr double SpareHeightCm = 20000.0;

	const TCHAR* const VegetationFolder = TEXT("Vegetation");

	void RunVegetationPlace(UWorld* World)
	{
		FString Problem = TEXT("Nur im Editor und bei beendetem Spieltest moeglich");
		if (World == nullptr || World->WorldType != EWorldType::Editor || !USLVegetationTool::Place(*World, Problem))
		{
			UE_LOG(LogSLEditor, Error, TEXT("Vegetation nicht aufgestellt: %s"), *Problem);
			return;
		}
		UE_LOG(LogSLEditor, Display, TEXT("PCG-Volumen stehen. Jetzt File > Save All, dann Editor schliessen und Tools/BuildVegetation.ps1 ausfuehren"));
	}

	const FAutoConsoleCommandWithWorld VegetationPlaceCommand(
		TEXT("sl.Vegetation.Place"),
		TEXT("Stellt die PCG-Volumen fuer Wald, Wiese und Strassenbaeume auf"),
		FConsoleCommandWithWorldDelegate::CreateStatic(&RunVegetationPlace));

	/** Der Zwischenspeicher des Geländes muss in die fertige Karte, sonst findet das Gras im Spiel keinen Boden. */
	bool SetUpLandscapeCache(UWorld& World)
	{
		APCGWorldActor* Manager = PCGHelpers::GetPCGWorldActor(&World);
		if (Manager == nullptr)
		{
			Manager = APCGWorldActor::CreatePCGWorldActor(&World);
		}
		if (Manager == nullptr || Manager->LandscapeCacheObject == nullptr)
		{
			return false;
		}
		// Nur beim Cooken: Im Editor liest PCG das Gelände direkt, und die Karte bleibt klein. [PRÜFEN] Gras im Spieltest ohne Cooken.
		Manager->LandscapeCacheObject->Modify();
		Manager->LandscapeCacheObject->SerializationMode = EPCGLandscapeCacheSerializationMode::SerializeOnlyAtCook;
		return true;
	}

	void SetUpVolume(APCGVolume& Volume, const FBox& Bounds, ESLPlantSet Set, UPCGGraph& Graph)
	{
		Volume.Modify();
		Volume.SetActorLocation(Bounds.GetCenter());
		UCubeBuilder* const Builder = NewObject<UCubeBuilder>();
		const FVector Size = Bounds.GetSize();
		Builder->X = static_cast<float>(Size.X);
		Builder->Y = static_cast<float>(Size.Y);
		Builder->Z = static_cast<float>(Size.Z);
		UActorFactory::CreateBrushForVolumeActor(&Volume, Builder);
		Volume.SetActorLabel(FString(TEXT("PCGVolume_")) + FSLVegetationAssets::GetGraphName(Set));
		Volume.SetFolderPath(VegetationFolder);
		// Das Volumen selbst ist leer, die Pflanzen liegen in seinen Teilstücken und laden mit der Umgebung.
		Volume.SetIsSpatiallyLoaded(false);

		UPCGComponent& Component = *Volume.PCGComponent;
		Component.Modify();
		Component.GenerationTrigger = Set == ESLPlantSet::Ground ? EPCGComponentGenerationTrigger::GenerateAtRuntime : EPCGComponentGenerationTrigger::GenerateOnDemand;
		Component.SetIsPartitioned(true);
		Component.SetGraph(&Graph);
	}
}

bool USLVegetationTool::Place(UWorld& World, FString& OutProblem)
{
	const FBox Bounds = GetGroundBounds(World);
	if (!Bounds.IsValid)
	{
		OutProblem = TEXT("Die Karte hat kein Gelaende");
		return false;
	}
	if (!SetUpLandscapeCache(World))
	{
		OutProblem = TEXT("PCG legt in dieser Karte keinen PCGWorldActor an. Ist das Plugin Procedural Content Generation Framework an?");
		return false;
	}
	for (const ESLPlantSet Set : { ESLPlantSet::Woody, ESLPlantSet::Ground, ESLPlantSet::Street })
	{
		UPCGGraph* const Graph = FSLVegetationAssets::LoadGraph(Set);
		if (Graph == nullptr)
		{
			OutProblem = FString::Printf(TEXT("%s fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), FSLVegetationAssets::GetGraphName(Set));
			return false;
		}
		APCGVolume* Volume = FindVolume(World, Set);
		if (Volume == nullptr)
		{
			Volume = World.SpawnActor<APCGVolume>();
		}
		if (Volume == nullptr || Volume->PCGComponent == nullptr)
		{
			OutProblem = TEXT("Der Editor legt kein PCG Volume an");
			return false;
		}
		SetUpVolume(*Volume, Bounds, Set, *Graph);
	}
	return true;
}

APCGVolume* USLVegetationTool::FindVolume(UWorld& World, ESLPlantSet Set)
{
	const FString GraphName = FSLVegetationAssets::GetGraphName(Set);
	for (TActorIterator<APCGVolume> It(&World); It; ++It)
	{
		const UPCGGraph* const Graph = It->PCGComponent != nullptr ? It->PCGComponent->GetGraph() : nullptr;
		if (Graph != nullptr && Graph->GetName() == GraphName)
		{
			return *It;
		}
	}
	return nullptr;
}

FBox USLVegetationTool::GetGroundBounds(UWorld& World)
{
	FBox Bounds(ForceInit);
	for (TActorIterator<ALandscapeProxy> It(&World); It; ++It)
	{
		Bounds += It->GetComponentsBoundingBox(/*bNonColliding*/ true);
	}
	return Bounds.IsValid ? Bounds.ExpandBy(FVector(0.0, 0.0, SpareHeightCm)) : Bounds;
}
