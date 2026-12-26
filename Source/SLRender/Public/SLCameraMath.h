// Rechenregeln der Kamera. Reine Funktionen ohne Zustand.

#pragma once

#include "CoreMinimal.h"

struct SLRENDER_API FSLCameraMath
{
	/** Anteil, um den sich ein nachlaufender Wert in DeltaTime seinem Ziel nähert. Unabhängig von der Bildrate. */
	static double GetFollowShare01(double DeltaTime, double LagSec);

	/** Dreht von From nach To, höchstens MaxDeg je Achse und immer auf dem kürzeren Weg. */
	static FRotator LimitTurn(const FRotator& From, const FRotator& To, double MaxDeg);

	/**
	 * Tempo der Belichtung in Blenden je Sekunde, bei dem ein Sprung um RangeEv100 nach Seconds
	 * nur noch 10 % vom Ziel entfernt ist.
	 */
	static double GetExposureSpeed(double Seconds, double RangeEv100);

	/** Kleinste Kugel um die Kamera, in die das Rechteck der vorderen Schnittebene passt. Sichtfeld waagerecht bei 16:9. */
	static double GetNearPlaneRadiusCm(double NearClipCm, double FovDeg);
};
