// Ersatz für ISLPlantTouch, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLPlantTouch.h"
#include "UObject/Object.h"

#include "SLNullPlantTouch.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullPlantTouch final : public UObject, public ISLPlantTouch
{
	GENERATED_BODY()

public:
	virtual float GetThicket01(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Place) const override { return 0.0f; }
	virtual void Bump(const UPrimitiveComponent& Plant, int32 BodyIndex, const FVector& Velocity, double MassKg) override {}
};
