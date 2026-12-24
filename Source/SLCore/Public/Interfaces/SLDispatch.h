// Schnittstelle ISLDispatch. Implementiert von Modul 060.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"

#include "SLDispatch.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLDispatch : public UInterface
{
	GENERATED_BODY()
};

/** Leitstelle der Notdienste. */
class SLCORE_API ISLDispatch
{
	GENERATED_BODY()

public:
	/** Fordert eine Einheit an. Eine ungültige FGuid heißt: nicht verfügbar. */
	virtual FGuid RequestUnit(FGameplayTag UnitType, FVector Location, int32 Priority) = 0;
};
