// Schnittstelle ISLCrowdQuery. Implementiert von Modul 051.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLCrowdQuery.generated.h"

class AActor;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLCrowdQuery : public UInterface
{
	GENERATED_BODY()
};

/** Auskunft über simulierte Passanten. */
class SLCORE_API ISLCrowdQuery
{
	GENERATED_BODY()

public:
	/** Kennungen aller Passanten im Umkreis. */
	virtual TArray<FGuid> GetNpcsInRadius(FVector Location, float RadiusCm) const = 0;

	/** Macht aus einem Passanten einen Actor. Kann nullptr liefern. */
	virtual AActor* PromoteToActor(FGuid Npc) = 0;
};
