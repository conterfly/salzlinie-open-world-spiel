// Schnittstelle ISLSurfaceQuery. Implementiert von Modul 009, erweitert von 026.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLSurfaceQuery.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLSurfaceQuery : public UInterface
{
	GENERATED_BODY()
};

/** Auskunft über den Untergrund an einem Ort. */
class SLCORE_API ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	/** Untergrund an der Weltposition in cm. */
	virtual FSLSurfaceState QuerySurface(FVector Location) const = 0;
};
