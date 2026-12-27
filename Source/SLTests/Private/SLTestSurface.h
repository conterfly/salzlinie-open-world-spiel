// Fester Anbieter von ISLSurfaceQuery für Tests, z. B. für nasse Straße.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "UObject/Object.h"

#include "SLTestSurface.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestSurface final : public UObject, public ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	virtual FSLSurfaceState QuerySurface(FVector Location) const override { return State; }

	FSLSurfaceState State;
};
