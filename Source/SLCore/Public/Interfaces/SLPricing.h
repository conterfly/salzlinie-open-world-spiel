// Schnittstelle ISLPricing. Implementiert von Modul 083.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLPricing.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLPricing : public UInterface
{
	GENERATED_BODY()
};

/** Dynamische Preise. */
class SLCORE_API ISLPricing
{
	GENERATED_BODY()

public:
	/** Preis in Cent. 0 heißt: kein Preis bekannt, nicht verkaufen. */
	virtual int64 GetPriceCents(FName Item, FName Shop) const = 0;
};
