// Ersatz für ISLWaterQuery, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWaterQuery.h"
#include "UObject/Object.h"

#include "SLNullWaterQuery.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullWaterQuery final : public UObject, public ISLWaterQuery
{
	GENERATED_BODY()

public:
	// 100 km unter Null: Ohne Wasser-Modul ist nichts unter Wasser.
	virtual float GetWaterHeight(FVector Location) const override { return -1.0e7f; }

	virtual FVector GetFlow(FVector Location) const override { return FVector::ZeroVector; }

	virtual void SetTideOffset(float Cm) override {}
};
