// Straße rund um einen Baublock, bis Modul 011 das Straßennetz baut.

#pragma once

#include "CoreMinimal.h"
#include "SLPartActor.h"

#include "SLStreetBlock.generated.h"

/** Fahrbahn, Bordsteine, Gehwege und Hof mit Kollision. Pivot ist die Mitte des Blocks auf Höhe der Fahrbahn. */
UCLASS()
class SLWORLD_API ASLStreetBlock : public ASLPartActor
{
	GENERATED_BODY()

public:
	virtual void OnConstruction(const FTransform& Transform) override;
};
