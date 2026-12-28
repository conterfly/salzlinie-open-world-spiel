// Stellt die PCG-Volumen für Wald, Wiese und Straßenbäume in eine Karte.
//
// Konsolenbefehl im Editor, er wirkt auf die geöffnete Karte:
// sl.Vegetation.Place   stellt fehlende Volumen auf und passt vorhandene an das Gelände an
// Danach entstehen Bäume und Büsche mit Tools/BuildVegetation.ps1 oder mit dem Befehl pcg.BuildComponents. Gras entsteht erst im Spiel.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantTypes.h"
#include "UObject/Object.h"

#include "SLVegetationTool.generated.h"

class APCGVolume;
class UWorld;

UCLASS()
class SLEDITOR_API USLVegetationTool : public UObject
{
	GENERATED_BODY()

public:
	/** Über das ganze Gelände der Karte. false mit Grund, wenn Gelände oder Graphen fehlen. */
	static bool Place(UWorld& World, FString& OutProblem);

	/** Das Volumen mit diesem Graphen oder nullptr. */
	static APCGVolume* FindVolume(UWorld& World, ESLPlantSet Set);

	/** Grundfläche und Höhe des Geländes mit Luft für Bäume und Brücken. Ungültig ohne Gelände. */
	static FBox GetGroundBounds(UWorld& World);
};
