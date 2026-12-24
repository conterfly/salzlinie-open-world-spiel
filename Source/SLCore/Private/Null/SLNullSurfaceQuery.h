// Ersatz für ISLSurfaceQuery, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "UObject/Object.h"

#include "SLNullSurfaceQuery.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullSurfaceQuery final : public UObject, public ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	// Trocken, Reibwert 1,0.
	virtual FSLSurfaceState QuerySurface(FVector Location) const override { return FSLSurfaceState(); }
};
