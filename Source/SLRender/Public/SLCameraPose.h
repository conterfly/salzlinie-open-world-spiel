// Wunschlage der Kamera vor der Kollision, zerlegt in Drehpunkt und Ausleger.
// Beim Moduswechsel bewegen sich die Teile einzeln, deshalb fährt die Kamera um die Figur herum statt durch sie hindurch.

#pragma once

#include "CoreMinimal.h"

struct FSLCameraPose
{
	/** Punkt über der Mitte der Figur, in der Welt. */
	FVector Pivot = FVector::ZeroVector;

	/** Versatz des Drehpunkts nach rechts. */
	double ShoulderCm = 0.0;

	/** Abstand hinter dem Drehpunkt. */
	double DistanceCm = 0.0;

	FRotator Rotation = FRotator::ZeroRotator;
	double FovDeg = 75.0;

	FVector GetShoulderLocation() const { return Pivot + FRotationMatrix(Rotation).GetScaledAxis(EAxis::Y) * ShoulderCm; }
	FVector GetLocation() const { return GetShoulderLocation() - Rotation.Vector() * DistanceCm; }
};
