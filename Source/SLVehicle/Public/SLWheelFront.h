// Vorderrad für das Chaos-Plugin. Nur Achse und Knochen zählen, denn Kräfte rechnet FSLVehicleDynamics mit Werten aus USLVehiclePhys.

#pragma once

#include "ChaosVehicleWheel.h"
#include "CoreMinimal.h"

#include "SLWheelFront.generated.h"

UCLASS()
class SLVEHICLE_API USLWheelFront final : public UChaosVehicleWheel
{
	GENERATED_BODY()

public:
	explicit USLWheelFront(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
