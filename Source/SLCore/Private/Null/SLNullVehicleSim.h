// Ersatz für ISLVehicleSim, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLVehicleSim.h"
#include "UObject/Object.h"

#include "SLNullVehicleSim.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullVehicleSim final : public UObject, public ISLVehicleSim
{
	GENERATED_BODY()

public:
	virtual void SetInput(FSLVehicleInput Input) override {}

	virtual FSLVehicleState GetState() const override { return FSLVehicleState(); }
};
