// Ersatz für ISLWanted, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWanted.h"
#include "UObject/Object.h"

#include "SLNullWanted.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullWanted final : public UObject, public ISLWanted
{
	GENERATED_BODY()

public:
	virtual int32 GetLevel() const override { return 0; }

	virtual void AddHeat(float Heat, FGameplayTag Reason) override {}
};
