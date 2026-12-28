// Namen der Parameter in M_Precipitation. USLFallComponent schreibt sie, das Material liest sie.

#pragma once

#include "CoreMinimal.h"

namespace SLFallParams
{
	/** Verschiebung durch Wind und Kamera (XYZ) und gefallene Strecke (W), beides in Vielfachen des Regenvolumens. */
	inline constexpr const TCHAR* Travel = TEXT("Travel");

	/** Wind minus Tempo der Kamera (XYZ) und mittleres Falltempo (W), in cm/s. */
	inline constexpr const TCHAR* Velocity = TEXT("Velocity");

	/** Belichtungszeit (s), Breite (cm), Anteil sichtbarer Tropfen (0 bis 1). */
	inline constexpr const TCHAR* Drop = TEXT("Drop");

	/** Farbe mal Helligkeit im Vergleich zum Himmel. */
	inline constexpr const TCHAR* Tint = TEXT("Tint");

	/** Licht eines Blitzes auf den Tropfen, in cd/m². */
	inline constexpr const TCHAR* FlashCdPerM2 = TEXT("FlashCdPerM2");
}
