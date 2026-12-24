// Ersatz für ISLNpcMemory, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLNpcMemory.h"
#include "UObject/Object.h"

#include "SLNullNpcMemory.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullNpcMemory final : public UObject, public ISLNpcMemory
{
	GENERATED_BODY()

public:
	virtual void Remember(FSLMemoryEntry Entry) override {}

	virtual TArray<FSLMemoryEntry> Recall(FGuid Npc, FGameplayTag Type) const override { return TArray<FSLMemoryEntry>(); }
};
