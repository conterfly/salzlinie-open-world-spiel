// Formen aller Bauteile aus FSLPartCatalog. Eigene Erstellung, keine fremden Modelle.

#pragma once

#include "CoreMinimal.h"
#include "SLMeshShape.h"

class USLPartShapeTable;

struct SLEDITOR_API FSLPartShapes
{
	/** Leere Form mit Log-Fehler bei unbekanntem Namen. */
	static FSLMeshShape Make(FName Part, const USLPartShapeTable& Table);
};
