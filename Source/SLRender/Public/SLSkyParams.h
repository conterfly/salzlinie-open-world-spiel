// Namen aller Parameter in MPC_Sky. USLCloudController schreibt sie, M_VolumetricCloud und M_NightSky lesen sie.

#pragma once

#include "CoreMinimal.h"

/** Alles Vektoren, weil ein Vektor in MPC_Sky so viel Platz braucht wie ein einzelner Wert. */
namespace SLSkyParams
{
	/** Je Schicht: Unterseite (m), Dicke (m), Schwelle in der Wetterkarte (0 bis 1), Dichte (1/m). */
	inline constexpr const TCHAR* LowLayer = TEXT("LowLayer");
	inline constexpr const TCHAR* MiddleLayer = TEXT("MiddleLayer");
	inline constexpr const TCHAR* HighLayer = TEXT("HighLayer");

	/** Je Schicht: Verschiebung der ersten Lage (XY) und der zweiten, gedrehten Lage (ZW), in Kacheln. */
	inline constexpr const TCHAR* LowOffset = TEXT("LowOffset");
	inline constexpr const TCHAR* MiddleOffset = TEXT("MiddleOffset");
	inline constexpr const TCHAR* HighOffset = TEXT("HighOffset");

	/** Kacheln je Meter: untere, mittlere, obere Schicht und grobes Rauschen. */
	inline constexpr const TCHAR* TilesPerM = TEXT("TilesPerM");

	/** Verschiebung des Rauschens (XYZ, in Kacheln) und wie stark es Ränder anfrisst (W, 0 bis 1). */
	inline constexpr const TCHAR* Noise = TEXT("Noise");

	/** Weiche des Randes, Regenanteil, Reichweite der dichten Luft um die Kamera (m). */
	inline constexpr const TCHAR* Shape = TEXT("Shape");

	/** Farbe der Tröpfchen. */
	inline constexpr const TCHAR* CloudColor = TEXT("CloudColor");

	/** Kamera (XYZ, m) und Lichtschwächung um sie herum (W, 1/m). Mitten in einer Wolke größer 0. */
	inline constexpr const TCHAR* Inside = TEXT("Inside");

	/** Blitz in den Wolken: Ort (XYZ, m) und Leuchtdichte (W, cd/m²). 0 heißt kein Blitz. */
	inline constexpr const TCHAR* Flash = TEXT("Flash");

	/** Richtung zum Mond (XYZ) und Kosinus seines halben Durchmessers (W). */
	inline constexpr const TCHAR* MoonDirection = TEXT("MoonDirection");

	/** Richtung vom Mond zur Sonne (XYZ), bestimmt die Phase. W: Leuchtdichte des Vollmonds in cd/m². */
	inline constexpr const TCHAR* MoonSun = TEXT("MoonSun");

	/** Himmelspol (XYZ), daran richtet sich das Mondgesicht aus. W: höchstens das Vielfache von Weiß. */
	inline constexpr const TCHAR* Pole = TEXT("Pole");

	/** Richtung zum Frühlingspunkt (XYZ). Mit Pole zusammen die Drehung des Sternenhimmels. */
	inline constexpr const TCHAR* SpringPoint = TEXT("SpringPoint");

	/** Leuchtdichte von Sternen der Größe 0 und der Milchstraße, beide in cd/m². */
	inline constexpr const TCHAR* Stars = TEXT("Stars");
}
