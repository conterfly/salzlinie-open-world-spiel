// Passt Fahrwerte und Sitzplan an ein fertiges Automodell an, damit Räder und Türen dort sitzen, wo man sie sieht.

#pragma once

#include "CoreMinimal.h"
#include "SLCarNames.h"

class USLSeatLayout;
class USLVehiclePhys;

struct FSLCarFit
{
	/** So weit muss das Modell nach vorn rücken, damit die Mitte des Radstands im Nullpunkt liegt. */
	double ShiftCm = 0.0;

	/** false, wenn nicht alle vier Räder erkannt sind. */
	bool bHasWheels = false;

	static FSLCarFit Find(TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Names);

	/** Radstand, Spur, Radgröße und Maße der Karosserie. Getriebe und Bremsen passen danach wieder zur Radgröße. */
	void ApplyTo(USLVehiclePhys& Phys, const FBox& BodyCm) const;

	/** Jede erkannte Tür rückt mit Griff und Standplatz an ihren Knochen. Bones ist schon um ShiftCm verschoben. */
	static void ApplyTo(USLSeatLayout& Layout, TConstArrayView<FSLCarBone> Bones, const FSLCarBones& Names);

private:
	double WheelbaseCm = 0.0;
	double FrontTrackCm = 0.0;
	double RearTrackCm = 0.0;
	double RadiusCm = 0.0;
};
