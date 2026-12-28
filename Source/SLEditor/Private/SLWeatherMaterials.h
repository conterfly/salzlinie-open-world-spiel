// Baut M_Precipitation für Regen und Sand.

#pragma once

#include "CoreMinimal.h"

class UMaterial;

struct FSLWeatherMaterials
{
	/** false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool BuildFall(UMaterial& Material);
};
