// Namen aller gemeinsamen Material-Parameter. Code, Mastermaterialien und Audit benutzen nur diese Konstanten.

#pragma once

#include "CoreMinimal.h"

/** Zustand einer Oberfläche, je 0 bis 1. Der Zahlenwert ist zugleich der Platz in Custom Primitive Data. */
enum class ESLSurfaceState : uint8
{
	Wetness,
	Dirt,
	Age,
	Count
};

/** Parameter in MPC_World, gelten für die ganze Karte. */
namespace SLWorldParams
{
	inline constexpr const TCHAR* Wetness = TEXT("Wetness");
	inline constexpr const TCHAR* Dirt = TEXT("Dirt");
	inline constexpr const TCHAR* Age = TEXT("Age");

	/** Uhrzeit, 0 bis 24. */
	inline constexpr const TCHAR* TimeOfDayHour = TEXT("TimeOfDayHour");

	/** Windgeschwindigkeit in m/s, XYZ in Weltachsen. */
	inline constexpr const TCHAR* WindMs = TEXT("WindMs");
}

/** Parameter der Mastermaterialien, je Instanz einstellbar. */
namespace SLMaterialParams
{
	// Texturen. Bodenebenen tragen ihren Namen davor, z. B. Asphalt_BaseColor.
	inline constexpr const TCHAR* BaseColor = TEXT("BaseColor");
	inline constexpr const TCHAR* Normal = TEXT("Normal");

	/** Rot = Verdeckung, Grün = Rauheit, Blau = Metall. */
	inline constexpr const TCHAR* Orm = TEXT("ORM");

	// Faktoren auf die Texturen
	inline constexpr const TCHAR* Color = TEXT("Color");
	inline constexpr const TCHAR* SecondColor = TEXT("SecondColor");
	inline constexpr const TCHAR* RoughnessFactor = TEXT("RoughnessFactor");
	inline constexpr const TCHAR* MetallicFactor = TEXT("MetallicFactor");

	/** Kantenlänge einer Kachel in der Welt. Bestimmt mit der Texturgröße die Texturdichte. */
	inline constexpr const TCHAR* TextureSizeM = TEXT("TextureSizeM");

	/** Projektion von drei Seiten statt über die UV des Meshes. Einziger Static Switch von M_Opaque. */
	inline constexpr const TCHAR* UseTriplanar = TEXT("UseTriplanar");

	// Anteil, mit dem die Werte aus MPC_World wirken. 0 = Innenraum, bleibt trocken und sauber.
	inline constexpr const TCHAR* WetnessShare01 = TEXT("WetnessShare01");
	inline constexpr const TCHAR* DirtShare01 = TEXT("DirtShare01");
	inline constexpr const TCHAR* AgeShare01 = TEXT("AgeShare01");

	/** 0 = Metall und Lack, 1 = Beton und Erde. Poröses wird bei Nässe dunkler. */
	inline constexpr const TCHAR* Porosity01 = TEXT("Porosity01");

	// Fenster und Leuchten (M_Emissive)
	inline constexpr const TCHAR* UseRoom = TEXT("UseRoom");
	inline constexpr const TCHAR* RoomSizeM = TEXT("RoomSizeM");
	inline constexpr const TCHAR* LitShare01 = TEXT("LitShare01");
	inline constexpr const TCHAR* LitBrightness = TEXT("LitBrightness");
	inline constexpr const TCHAR* DayBrightness01 = TEXT("DayBrightness01");

	// Autolack (M_CarPaint)
	inline constexpr const TCHAR* FlakeDensity01 = TEXT("FlakeDensity01");
	inline constexpr const TCHAR* ClearCoatRoughness = TEXT("ClearCoatRoughness");
}
