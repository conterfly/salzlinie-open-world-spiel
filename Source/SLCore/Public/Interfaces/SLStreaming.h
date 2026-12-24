// Schnittstelle ISLStreaming. Implementiert von Modul 010.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLStreaming.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLStreaming : public UInterface
{
	GENERATED_BODY()
};

/** Lädt Weltbereiche im Voraus. */
class SLCORE_API ISLStreaming
{
	GENERATED_BODY()

public:
	/** Fordert den Bereich um den Ort an. */
	virtual void RequestPreload(FVector Location, float RadiusCm) = 0;

	/** Ist der Bereich am Ort vollständig geladen? */
	virtual bool IsReady(FVector Location) const = 0;
};
