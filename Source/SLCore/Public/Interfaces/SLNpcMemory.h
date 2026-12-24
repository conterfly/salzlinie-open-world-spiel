// Schnittstelle ISLNpcMemory. Implementiert von Modul 053.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLNpcMemory.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLNpcMemory : public UInterface
{
	GENERATED_BODY()
};

/** Gedächtnis der Passanten, 7 Spieltage. */
class SLCORE_API ISLNpcMemory
{
	GENERATED_BODY()

public:
	/** Merkt sich eine Tat. */
	virtual void Remember(FSLMemoryEntry Entry) = 0;

	/** Erinnerungen eines Passanten zu einem Thema. */
	virtual TArray<FSLMemoryEntry> Recall(FGuid Npc, FGameplayTag Type) const = 0;
};
