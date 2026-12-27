// Hinterrad für das Chaos-Plugin. Nur Achse und Knochen zählen, denn Kräfte rechnet FSLVehicleDynamics mit Werten aus USLVehiclePhys.

#pragma once

#include "ChaosVehicleWheel.h"
#include "CoreMinimal.h"

#include "SLWheelRear.generated.h"

UCLASS()
class SLVEHICLE_API USLWheelRear final : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	explicit USLWheelRear(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
