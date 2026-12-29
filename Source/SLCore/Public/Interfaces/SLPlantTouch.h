// Schnittstelle ISLPlantTouch. Implementiert von Modul 015, erweitert in Modul 026.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLPlantTouch.generated.h"

class UPrimitiveComponent;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLPlantTouch : public UInterface
{
	GENERATED_BODY()
};

/** Was passiert, wenn jemand in einen Busch oder gegen einen Baum läuft. Component und Nummer kommen aus dem Overlap oder dem Treffer. */
class SLCORE_API ISLPlantTouch
{
	GENERATED_BODY()

public:
	/** So fest hält das Gestrüpp an dieser Stelle: 0 = frei, 1 = kein Durchkommen. Am Rand wenig, in der Mitte viel. Ist es keine Pflanze, 0. */
	virtual float GetThicket01(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Place) const = 0;

	/** Etwas ist mit diesem Tempo (cm/s) dagegen gestoßen. Bäume und Büsche wackeln, alles andere bleibt still. */
	virtual void Bump(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Velocity, double MassKg) = 0;
};
