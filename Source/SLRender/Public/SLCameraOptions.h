// Schalter des Spielers für die Kamera. Jeder Effekt lässt sich einzeln abstellen.
//
// Es sind Konsolenvariablen, damit das Optionsmenü (Modul 098) sie setzen kann, ohne SLRender zu kennen:
//   sl.Camera.MotionBlur 0          Bewegungsunschärfe
//   sl.Camera.Vignette 0            dunkle Bildränder
//   sl.Camera.Shake 0.5             Erschütterung, 0 bis 1
//   sl.Camera.Roll 0                Schräglage in Kurven
//   sl.Camera.SpeedFov 0            breiteres Sichtfeld bei Tempo
//   sl.Camera.SmoothExposure 0      Belichtung springt sofort statt langsam
//   sl.Camera.MouseSensitivity 1.5  Maus
//   sl.Camera.StickSensitivity 1.5  Gamepad
//   sl.Camera.InvertY 1             Maus und Stick nach oben senken den Blick

#pragma once

#include "CoreMinimal.h"

/** Nur im Game Thread benutzen. */
struct SLRENDER_API FSLCameraOptions
{
	static bool IsMotionBlurOn();
	static bool IsVignetteOn();
	static bool IsRollOn();
	static bool IsSpeedFovOn();
	static bool IsExposureSmooth();
	static float GetShake01();
	static float GetMouseFactor();
	static float GetStickFactor();
	static bool IsLookInverted();
};
