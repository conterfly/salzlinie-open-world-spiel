// Schnittstelle ISLDebugInfo: Was ein Actor über sich im Gameplay Debugger zeigt (Taste Apostroph, Kategorie SL).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLDebugInfo.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLDebugInfo : public UInterface
{
	GENERATED_BODY()
};

/** Implementiert von Figur (031), Fahrzeug (041) und später von den NPCs (051). */
class SLCORE_API ISLDebugInfo
{
	GENERATED_BODY()

public:
	/** Fügt kurze Zeilen hinzu, höchstens etwa 10. Ohne Umlaute, denn sie stehen auch im Log. */
	virtual void AddDebugLines(TArray<FString>& OutLines) const = 0;
};
