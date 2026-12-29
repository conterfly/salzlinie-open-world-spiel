// Baut M_FarLight: Laternen als Lichtpunkte bis 10 km.

#pragma once

#include "CoreMinimal.h"

class UMaterial;

struct FSLFarLightMaterial
{
	static constexpr const TCHAR* MaterialName = TEXT("M_FarLight");

	/** false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool Build(UMaterial& Material);
};
