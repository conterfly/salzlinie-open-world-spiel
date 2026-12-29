// Namen der Parameter in M_Precipitation und M_RainSplash. USLFallComponent und USLRainSplashComponent schreiben sie, die Materialien lesen sie.

#pragma once

#include "CoreMinimal.h"

namespace SLFallParams
{
	/** Verschiebung durch Wind und Kamera (XYZ) und gefallene Strecke (W), beides in Vielfachen des Regenvolumens. */
	inline constexpr const TCHAR* Travel = TEXT("Travel");

	/** Wind minus Tempo der Kamera (XYZ) und mittleres Falltempo (W), in cm/s. */
	inline constexpr const TCHAR* Velocity = TEXT("Velocity");

	/** Wind in cm/s. Sagt, von wo der Tropfen kommt, auch wenn die Kamera fährt. */
	inline constexpr const TCHAR* Wind = TEXT("Wind");

	/** Belichtungszeit (s), Breite (cm), Anteil sichtbarer Tropfen (0 bis 1). */
	inline constexpr const TCHAR* Drop = TEXT("Drop");

	/** Ort der Kamera in cm. Damit findet jeder Tropfen das Dach über sich. */
	inline constexpr const TCHAR* Eye = TEXT("Eye");

	/** Farbe mal Anteil des Lichts, das ein Tropfen zurückwirft. */
	inline constexpr const TCHAR* Tint = TEXT("Tint");

	/** Licht eines Blitzes auf den Tropfen, in cd/m². */
	inline constexpr const TCHAR* FlashCdPerM2 = TEXT("FlashCdPerM2");

	/** Anteil der Spritzer, die zu sehen sind (0 bis 1). Nur M_RainSplash. */
	inline constexpr const TCHAR* Shown01 = TEXT("Shown01");
}
