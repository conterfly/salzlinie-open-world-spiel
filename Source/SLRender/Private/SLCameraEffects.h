// Bildeffekte der Kamera: Tempo der Belichtung, dunklere Nacht, Bewegungsunschärfe und Vignette.

#pragma once

#include "CoreMinimal.h"

class UCurveFloat;
class USLCameraSettings;
struct FPostProcessSettings;

struct FSLCameraEffects
{
	/** Belichtungskorrektur in Blenden über der Helligkeit der Szene. */
	static UCurveFloat* CreateNightCurve(UObject& Outer, const USLCameraSettings& Settings);

	/** Trägt die Werte ein und beachtet dabei die Schalter aus FSLCameraOptions. */
	static void Apply(const USLCameraSettings& Settings, UCurveFloat* NightCurve, FPostProcessSettings& OutPost);
};
