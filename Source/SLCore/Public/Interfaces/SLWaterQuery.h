// Schnittstelle ISLWaterQuery. Implementiert von Modul 024.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLWaterQuery.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLWaterQuery : public UInterface
{
	GENERATED_BODY()
};

/** Auskunft über Wasserstand und Strömung. */
class SLCORE_API ISLWaterQuery
{
	GENERATED_BODY()

public:
	/** Höhe der Wasseroberfläche in cm (Welt-Z). */
	virtual float GetWaterHeight(FVector Location) const = 0;

	/** Strömung in cm/s. */
	virtual FVector GetFlow(FVector Location) const = 0;

	/** Verschiebt den Meeresspiegel für Ebbe und Flut. */
	virtual void SetTideOffset(float Cm) = 0;
};
