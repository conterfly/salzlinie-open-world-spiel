// Baut M_Precipitation für Regen und Sand.

#pragma once

#include "CoreMinimal.h"

class UMaterial;
class UMaterialParameterCollection;
class UTexture;

struct FSLWeatherMaterials
{
	/** RoofMap ist RT_RoofMap, damit unter Dächern nichts fällt. false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool BuildFall(UMaterial& Material, UMaterialParameterCollection& World, UTexture& RoofMap);
};
