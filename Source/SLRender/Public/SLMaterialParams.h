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

/** Weitere Plätze in Custom Primitive Data, nur für Leuchtendes. Ohne eigenen Wert liest der Shader überall 0. */
namespace SLGlowData
{
	/** 0 = volle Helligkeit, 1 = aus. */
	inline constexpr int32 Off01 = 3;

	/** Fenster: Anteil heller Zimmer plus OwnShareBase. Darunter gilt LitShare01 des Materials. */
	inline constexpr int32 LitShare01 = 4;
	inline constexpr float OwnShareBase = 1.0f;

	/** Fenster: verschiebt die Reihenfolge der Zimmer, jede Nacht anders. */
	inline constexpr int32 RoomShift01 = 5;

	/** Lichter in der Ferne: Es brennen alle, deren Reihenfolge ab Gone01 und unter 1 - Waiting01 liegt. */
	inline constexpr int32 Waiting01 = 4;
	inline constexpr int32 Gone01 = 5;
}

/** Parameter in MPC_World, gelten für die ganze Karte. */
namespace SLWorldParams
{
	inline constexpr const TCHAR* Wetness = TEXT("Wetness");
	inline constexpr const TCHAR* Dirt = TEXT("Dirt");
	inline constexpr const TCHAR* Age = TEXT("Age");

	/** Dürre, 0 bis 1. Gras wird zuerst gelb, feuchte Stellen und Bäume halten länger durch. */
	inline constexpr const TCHAR* Drought = TEXT("Drought");

	/** Nässe und Füllung der Pfützen: im Schatten, bei Sonne nur vormittags, nur mittags, nur nachmittags. Schreibt mit den nächsten sechs USLWetnessSubsystem. */
	inline constexpr const TCHAR* WetBySun = TEXT("WetBySun");
	inline constexpr const TCHAR* FillBySun = TEXT("FillBySun");

	/** Tropfenringe im Wasser, 0 = kein Regen, 1 = starker Regen. */
	inline constexpr const TCHAR* RainRings = TEXT("RainRings");

	/** Diesen Anteil der Nässe drückt ein Reifen zur Seite. */
	inline constexpr const TCHAR* TireClear = TEXT("TireClear01");

	/** Lage der vier Karten rund um die Kamera: Mitte (cm, XY), Uhr (nur Reifen) und Kantenlänge (cm). */
	inline constexpr const TCHAR* RoofMap = TEXT("RoofMap");
	inline constexpr const TCHAR* PuddleMap = TEXT("PuddleMap");
	inline constexpr const TCHAR* TireMap = TEXT("TireMap");
	inline constexpr const TCHAR* PrintMap = TEXT("PrintMap");

	/** Uhrzeit, 0 bis 24. */
	inline constexpr const TCHAR* TimeOfDayHour = TEXT("TimeOfDayHour");

	/** Windgeschwindigkeit in m/s, XYZ in Weltachsen. */
	inline constexpr const TCHAR* WindMs = TEXT("WindMs");

	/** So weit neigt sich die Spitze eines Baums in einer Böe, in cm. Kommt mit WindMs aus FSLWind. */
	inline constexpr const TCHAR* WindTipCm = TEXT("WindTipCm");

	/** Spuren im Gras: Mitte des Quadrats (cm, XY), Uhr und Kantenlänge (cm). Schreibt USLFoliageInteractionSubsystem. */
	inline constexpr const TCHAR* GrassTracks = TEXT("GrassTracks");

	/** Sechs Körper, denen Zweige ausweichen: Ort und Halbmesser. Dazu ein Stamm, der gerade wackelt: Fuß und Ausschlag, je XY. */
	inline constexpr const TCHAR* Pushes[] = { TEXT("Push0"), TEXT("Push1"), TEXT("Push2"), TEXT("Push3"), TEXT("Push4"), TEXT("Push5") };
	inline constexpr const TCHAR* Shake = TEXT("Shake");

	/** Uhr der Partikel in Sekunden. Steht in der Pause. Schreibt USLFxSubsystem. */
	inline constexpr const TCHAR* FxClockSec = TEXT("FxClockSec");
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

	// Lichter in der Ferne (M_FarLight)
	inline constexpr const TCHAR* FarStartM = TEXT("FarStartM");
	inline constexpr const TCHAR* FarPixelCount = TEXT("FarPixelCount");

	// Pflanzen (M_Foliage)
	/** Bewegung im Vergleich zu einem Baum. 1 = Baum, Gras und Büsche weniger. */
	inline constexpr const TCHAR* SwayShare01 = TEXT("SwayShare01");

	/** Farbe des Lichts, das von hinten durch ein Blatt scheint. */
	inline constexpr const TCHAR* LeafLight = TEXT("LeafLight");

	/** Farbe einer vertrockneten Pflanze, beim Gelände mit dem Namen der Bodenebene davor. */
	inline constexpr const TCHAR* DryColor = TEXT("DryColor");

	/** So stark vertrocknet eine Pflanze in der schlimmsten Dürre. 1 = Gras, 0 = Holz. */
	inline constexpr const TCHAR* DryShare01 = TEXT("DryShare01");

	/** Weicht Figuren und Autos aus. Nur für Gras, kostet eine Textur im Vertex Shader. */
	inline constexpr const TCHAR* UseTracks = TEXT("UseTracks");
	inline constexpr const TCHAR* TrackMap = TEXT("TrackMap");

	// Nässe und Spuren. Die vier Karten schreibt USLWetnessSubsystem, die Tropfenringe laufen als Daumenkino.
	/** 1 = Boden, auf dem Pfützen stehen können. */
	inline constexpr const TCHAR* PuddleShare01 = TEXT("PuddleShare01");
	inline constexpr const TCHAR* RoofTexture = TEXT("RoofTexture");
	inline constexpr const TCHAR* PuddleTexture = TEXT("PuddleTexture");
	inline constexpr const TCHAR* TireTexture = TEXT("TireTexture");
	inline constexpr const TCHAR* PrintTexture = TEXT("PrintTexture");

	/** 1 = Boden, auf dem man Abdrücke, Matsch und Gummi sieht. Sonst läge auf jedem Tisch, was darunter auf dem Boden ist. */
	inline constexpr const TCHAR* PrintShare01 = TEXT("PrintShare01");
	inline constexpr const TCHAR* RainRipple = TEXT("RainRipple");

	// Autolack (M_CarPaint)
	inline constexpr const TCHAR* FlakeDensity01 = TEXT("FlakeDensity01");
	inline constexpr const TCHAR* ClearCoatRoughness = TEXT("ClearCoatRoughness");
}
