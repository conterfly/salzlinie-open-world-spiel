// Ersatz für ISLDamageable, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLDamageable.h"
#include "UObject/Object.h"

#include "SLNullDamageable.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullDamageable final : public UObject, public ISLDamageable
{
	GENERATED_BODY()

public:
	virtual void ApplyHit(const FSLHitInfo& Hit) override {}
};
