// Ersatz für ISLPricing, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLPricing.h"
#include "UObject/Object.h"

#include "SLNullPricing.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullPricing final : public UObject, public ISLPricing
{
	GENERATED_BODY()

public:
	virtual int64 GetPriceCents(FName Item, FName Shop) const override { return 0; }
};
