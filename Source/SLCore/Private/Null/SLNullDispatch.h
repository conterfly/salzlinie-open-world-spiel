// Ersatz für ISLDispatch, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLDispatch.h"
#include "UObject/Object.h"

#include "SLNullDispatch.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullDispatch final : public UObject, public ISLDispatch
{
	GENERATED_BODY()

public:
	virtual FGuid RequestUnit(FGameplayTag UnitType, FVector Location, int32 Priority) override { return FGuid(); }
};
