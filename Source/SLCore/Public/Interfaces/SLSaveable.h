// Schnittstelle ISLSaveable. Implementiert von Modul 004, alle mit Zustand.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLSaveable.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLSaveable : public UInterface
{
	GENERATED_BODY()
};

/** Objekt mit Zustand, der in den Spielstand gehört. */
class SLCORE_API ISLSaveable
{
	GENERATED_BODY()

public:
	/** Eindeutiger, dauerhaft gleicher Name des Speicherblocks. */
	virtual FName GetSaveId() const = 0;

	/** Schreibt den Zustand in den Block. */
	virtual void WriteSave(FArchive& Ar) = 0;

	/** Liest den Zustand. Version ist die Fassung, mit der gespeichert wurde. */
	virtual void ReadSave(FArchive& Ar, int32 Version) = 0;
};
