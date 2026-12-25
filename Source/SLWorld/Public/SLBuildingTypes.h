// Maße und Grundtypen für Gebäude und Straße (Modul 013).
//
// Koordinaten eines Teils: Pivot unten links, von außen gesehen. X nach rechts, Y nach außen, Z nach oben.

#pragma once

#include "CoreMinimal.h"

#include "SLBuildingTypes.generated.h"

/** Bestimmt Fenster, Türen, Gesimse und Materialien. */
UENUM(BlueprintType)
enum class ESLBuildingStyle : uint8
{
	/** Backstein */
	Brick,
	/** Putz mit Stuck */
	Plaster,
	/** Beton */
	Concrete
};

UENUM(BlueprintType)
enum class ESLRoofType : uint8
{
	/** Flachdach mit Attika */
	Flat,
	/** Satteldach, First parallel zur Straße */
	Gable
};

UENUM(BlueprintType)
enum class ESLFacadeSide : uint8
{
	/** Schauseite mit Gesimsen */
	Street,
	/** Hofseite: Fenster, aber keine Gesimse */
	Yard,
	/** Brandwand zum Nachbarn, ohne Öffnungen */
	Party
};

struct FSLBuildingDims
{
	/** Raster, horizontal. */
	static constexpr double GridCm = 50.0;

	static constexpr double FloorHeightCm = 320.0;

	/** Breite einer Achse und damit jedes Fassadenteils. */
	static constexpr double BayWidthCm = 300.0;

	static constexpr double WallThicknessCm = 30.0;
	static constexpr double ParapetHeightCm = 50.0;

	/** Lichte Öffnung der Türen. */
	static constexpr double DoorWidthCm = 95.0;
	static constexpr double DoorHeightCm = 210.0;

	/** Anstieg des Satteldachs je Achse in der Tiefe, etwa 35 Grad. */
	static constexpr double RoofRiseCm = 210.0;

	/** So tief reichen Erdgeschoss und Straßenteile in den Boden, damit kein Spalt bleibt. */
	static constexpr double FootingCm = 20.0;
};

/** Querschnitt vom Block nach außen: Gehweg, Parkstreifen, zwei Fahrspuren, Parkstreifen, Gehweg. Z = 0 ist die Fahrbahn. */
struct FSLStreetDims
{
	/** Fläche der Gebäude samt Hof. */
	static constexpr double BlockLengthCm = 9000.0;
	static constexpr double BlockWidthCm = 6000.0;

	/** Tiefe aller Gebäude eines Blocks, der Rest ist Hof. */
	static constexpr double BuildingDepthCm = 1200.0;

	/** Gehweg einschließlich Bordstein. */
	static constexpr double SidewalkWidthCm = 300.0;
	static constexpr double CurbWidthCm = 15.0;
	static constexpr double CurbHeightCm = 14.0;

	/** Bordstein an den Ausfahrten. */
	static constexpr double LoweredCurbHeightCm = 3.0;

	static constexpr double ParkingWidthCm = 220.0;
	static constexpr double LaneWidthCm = 325.0;
	static constexpr double RoadWidthCm = 2.0 * (ParkingWidthCm + LaneWidthCm);

	/** Länge der Teile entlang der Straße. */
	static constexpr double SidewalkLengthCm = 300.0;
	static constexpr double RoadLengthCm = 600.0;

	/** So weit reicht das Eckstück des äußeren Gehwegs an der Fahrbahn entlang. Der Rest geht in Teilen von 3 m auf. */
	static constexpr double OuterCornerArmCm = 490.0;

	/** Kantenlänge einer Hofplatte. */
	static constexpr double YardTileCm = 600.0;
};

/** Ein Bauteil an seinem Platz, relativ zum Actor. */
struct FSLPlacedPart
{
	/** Name in FSLPartCatalog und USLBuildingKit. */
	FName Part;

	FTransform Transform;

	/** Fenster: Die ganze Zahl wählt eins der 8 Zimmer, der Rest entscheidet, ob nachts Licht brennt. */
	float RoomSeed = 0.0f;

	/** Verschiebt die Textur, damit sie über Teilegrenzen hinweg durchläuft. */
	FVector2f UvOffsetM = FVector2f::ZeroVector;
};

/** Umlaufende Seiten eines Rechtecks: 0 vorn, 1 rechts, 2 hinten, 3 links, jeweils von außen gesehen von links nach rechts. */
struct SLWORLD_API FSLRectSides
{
	static constexpr int32 Count = 4;

	/** Koordinaten am linken Ende einer Seite. Das Rechteck liegt bei X 0 bis Length und Y 0 bis -Width. */
	static FTransform GetFrame(int32 Side, double LengthCm, double WidthCm);

	static double GetLengthCm(int32 Side, double LengthCm, double WidthCm) { return Side % 2 == 0 ? LengthCm : WidthCm; }
};
