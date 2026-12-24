// Schnittstelle ISLWanted. Implementiert von Modul 063.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"

#include "SLWanted.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLWanted : public UInterface
{
	GENERATED_BODY()
};

/** Fahndungsstufe des Spielers. */
class SLCORE_API ISLWanted
{
	GENERATED_BODY()

public:
	/** Fahndungsstufe 0 bis 5. */
	virtual int32 GetLevel() const = 0;

	/** Erhöht den Fahndungsdruck mit sichtbarem Grund. */
	virtual void AddHeat(float Heat, FGameplayTag Reason) = 0;
};
