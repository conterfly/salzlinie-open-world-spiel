// Ersatz für ISLSaveable, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
#include "UObject/Object.h"

#include "SLNullSaveable.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullSaveable final : public UObject, public ISLSaveable
{
	GENERATED_BODY()

public:
	virtual FName GetSaveId() const override { return NAME_None; }

	virtual void WriteSave(FArchive& Ar) override {}

	virtual void ReadSave(FArchive& Ar, int32 Version) override {}
};
