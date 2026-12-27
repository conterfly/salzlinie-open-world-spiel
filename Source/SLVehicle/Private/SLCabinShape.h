// Quader für den Platzhalter eines Autos: hohl, mit Sitzen und Lenkrad, damit man die Figur einsteigen und fahren sieht.

#pragma once

#include "CoreMinimal.h"

class USLVehicleHull;
class USLVehicleSeatComponent;

namespace SLCabinShape
{
	/** Fester Aufbau. Vor und hinter den Türen nur InnerTrackCm breit, damit die Räder daneben sichtbar bleiben. */
	TArray<FBox> MakeBody(const USLVehicleHull& Hull, const USLVehicleSeatComponent& Seats, double InnerTrackCm);

	/** Türblatt in diesem Winkel, als Lage eines Würfels mit 100 cm Kante. */
	FTransform MakeDoor(const USLVehicleSeatComponent& Seats, int32 Door, double AngleDeg);

	/** Balken als Lenkrad, ebenso. */
	FTransform MakeSteeringWheel(const USLVehicleSeatComponent& Seats, double WheelDeg);

	/** Lage eines Würfels mit 100 cm Kante, der diesen Quader füllt. */
	FTransform ToCube(const FBox& Box);
}
