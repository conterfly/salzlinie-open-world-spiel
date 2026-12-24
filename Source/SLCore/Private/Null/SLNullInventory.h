// Ersatz für ISLInventory, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLInventory.h"
#include "UObject/Object.h"

#include "SLNullInventory.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullInventory final : public UObject, public ISLInventory
{
	GENERATED_BODY()

public:
	virtual void AddItem(FName Item, int32 Count) override {}

	virtual bool RemoveItem(FName Item, int32 Count) override { return false; }

	virtual int32 GetCount(FName Item) const override { return 0; }
};
