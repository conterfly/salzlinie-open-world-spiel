// Schnittstelle ISLDamageable. Implementiert von Modul 020, 048, 075.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLDamageable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLDamageable : public UInterface
{
	GENERATED_BODY()
};

/** Objekt, das Schaden nimmt. */
class SLCORE_API ISLDamageable
{
	GENERATED_BODY()

public:
	/** Wendet einen Treffer an. */
	virtual void ApplyHit(const FSLHitInfo& Hit) = 0;
};
