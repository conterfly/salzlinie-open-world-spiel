// Baut aus Höhen- und Oberflächenkarte ein Landscape und prüft es.
//
// Konsolenbefehle im Editor, sie wirken auf die geöffnete Karte:
// sl.Heightmap.Import   legt das Gelände aus SourceArt/009_Terrain an
// sl.Heightmap.Check    prüft die Karten und vergleicht Bild und Kollision

#pragma once

#include "CoreMinimal.h"
#include "SLTerrainMaps.h"
#include "UObject/Object.h"

#include "SLHeightmapTool.generated.h"

class ALandscape;
class ULandscapeLayerInfoObject;
class UWorld;
struct FLandscapeImportLayerInfo;

UCLASS()
class SLEDITOR_API USLHeightmapTool : public UObject
{
	GENERATED_BODY()

public:
	/** Höchstdauer eines Imports (Modul 009). */
	static constexpr double MaxImportTimeSec = 30.0;

	/** Größter erlaubter Abstand zwischen Bild und Kollision (Modul 009). */
	static constexpr double MaxHeightErrorCm = 2.0;

	/** Liest die eigenen Karten aus SourceArt/009_Terrain. */
	static bool LoadPrototypeMaps(FSLTerrainMaps& OutMaps, FString& OutProblem);

	/** Größe des Geländes von L_Veyara. */
	static FSLTerrainSpec GetWorldSpec();

	/** Liest die Karten von L_Veyara aus SourceArt/011_Strassennetz. Die Straßen sind darin noch nicht eingeebnet, siehe FSLRoadTerrain::FitMaps. */
	static bool LoadWorldMaps(FSLTerrainMaps& OutMaps, FString& OutProblem);

	/**
	 * Legt ein Landscape mit bemalten Ebenen an, die Mitte liegt im Ursprung.
	 * nullptr mit Grund, wenn die Karte schon eins hat: Handarbeit wird nie überschrieben.
	 */
	static ALandscape* Import(UWorld& World, const FSLTerrainMaps& Maps, const FSLTerrainSpec& Spec, FString& OutProblem);

	/**
	 * Vergleicht zufällige Rasterpunkte des Bildes mit der Kollision.
	 * false mit Grund, wenn es kein Gelände gibt, die Kollision fehlt oder die Nanite-Daten veraltet sind.
	 */
	static bool MeasureHeightError(UWorld& World, int32 PointCount, double& OutMaxErrorCm, FString& OutProblem);

private:
	/** Gewichte je Ebene: 255 an den Punkten mit dieser Oberfläche, sonst 0. */
	static TArray<FLandscapeImportLayerInfo> MakeLayerData(const FSLTerrainMaps& Maps, const TArray<ULandscapeLayerInfoObject*>& Layers);

	static void EnableNanite(ALandscape& Landscape);
};
