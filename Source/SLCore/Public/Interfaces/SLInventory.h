// Schnittstelle ISLInventory. Implementiert von Modul 076.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLInventory.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLInventory : public UInterface
{
	GENERATED_BODY()
};

/** Ausrüstung und Gegenstände. */
class SLCORE_API ISLInventory
{
	GENERATED_BODY()

public:
	/** Fügt Gegenstände hinzu. */
	virtual void AddItem(FName Item, int32 Count) = 0;

	/** Entfernt Gegenstände. Falsch, wenn zu wenige da sind, dann bleibt alles unverändert. */
	virtual bool RemoveItem(FName Item, int32 Count) = 0;

	/** Anzahl im Besitz. */
	virtual int32 GetCount(FName Item) const = 0;
};
