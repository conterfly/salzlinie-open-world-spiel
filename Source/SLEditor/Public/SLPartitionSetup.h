// Richtet World Partition einer Karte ein: Raster, Fernmodelle, Data Layer und das passende Raster für jeden Actor.
//
// Konsolenbefehl im Editor, er wirkt auf die geöffnete Karte und ihre geladenen Actors: sl.Map.ApplyGrids

#pragma once

#include "CoreMinimal.h"

class AActor;
class ALandscape;
class UClass;
class UDataLayerAsset;
class UHLODLayer;
class USLStreamingSettings;
class UWorld;

struct SLEDITOR_API FSLPartitionSetup
{
	/** Schaltet das Nachladen ein und ersetzt alle Raster der Karte. false mit Grund, wenn World Partition fehlt oder ein anderes Verfahren nutzt. */
	static bool ApplyGrids(UWorld& World, const USLStreamingSettings& Settings, TConstArrayView<UHLODLayer*> DistanceModels, FString& OutProblem);

	/** Trägt fehlende Data Layer ein. DL_Night ist am Anfang aus, alle anderen sind an. false mit Grund, wenn das nicht geht. */
	static bool AddDataLayers(UWorld& World, TConstArrayView<UDataLayerAsset*> Layers, FString& OutProblem);

	/** Gibt geladenen Actors ohne Raster das passende. Eine Wahl von Hand bleibt. Liefert die Zahl der geänderten. */
	static int32 AssignActors(UWorld& World, const USLStreamingSettings& Settings);

	/** Teilt das Gelände in Stücke, die einzeln laden, jedes höchstens so groß wie eine Zelle des gröbsten Rasters. */
	static bool SplitLandscape(UWorld& World, ALandscape& Landscape, const USLStreamingSettings& Settings, FString& OutProblem);

	/** Unterschiede zwischen der Karte und DA_StreamingSettings. Leer, wenn alles passt. */
	static TArray<FString> FindProblems(const UWorld& World, const USLStreamingSettings& Settings);

	/** Gelände und PCG verteilen ihre Teile selbst. Sie brauchen kein eigenes Raster und laden im ersten, dem gröbsten. */
	static bool SplitsItself(const UClass& Class);

	/** Längste Kante des Quaders um einen Actor. */
	static double GetSizeCm(const FBox& Bounds) { return Bounds.IsValid ? Bounds.GetSize().GetMax() : 0.0; }
};
