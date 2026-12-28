#include "SLTeleportTable.h"

#include "SLBuildingTypes.h"

namespace
{
	/** Etwa Hüfthöhe. Der Boden darunter wird beim Springen gesucht. */
	constexpr double PlaceHeightCm = 100.0;

	/** Freies Gelände südlich des Blocks, von dort sieht man ihn ganz. */
	constexpr double DistantCm = 15000.0;

	// Abstände von der Hausflucht nach außen
	constexpr double SidewalkCm = FSLStreetDims::SidewalkWidthCm / 2.0;
	constexpr double NearLaneCm = FSLStreetDims::SidewalkWidthCm + FSLStreetDims::ParkingWidthCm + FSLStreetDims::LaneWidthCm / 2.0;
	constexpr double RoadMiddleCm = FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm / 2.0;
	constexpr double OuterSidewalkCm = FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm + FSLStreetDims::SidewalkWidthCm / 2.0;

	/**
	 * SideX und SideY sind -1, 0 oder 1 und wählen Seite oder Ecke. Süden ist +Y, Osten +X.
	 * Yaw 0 schaut nach Osten, 90 nach Süden.
	 */
	FSLDebugPlace MakePlace(const TCHAR* Name, int32 SideX, int32 SideY, double OutsideCm, double Yaw)
	{
		FSLDebugPlace Place;
		Place.Name = Name;
		Place.Map = TEXT("L_M1");
		Place.Location.X = SideX * (FSLStreetDims::BlockLengthCm / 2.0 + OutsideCm);
		Place.Location.Y = SideY * (FSLStreetDims::BlockWidthCm / 2.0 + OutsideCm);
		Place.Location.Z = PlaceHeightCm;
		Place.View = FRotator(0.0, Yaw, 0.0);
		return Place;
	}
}

TArray<FSLDebugPlace> FSLTeleportTable::GetPrototypePlaces()
{
	return {
		MakePlace(TEXT("Gehweg_Sued"), 0, 1, SidewalkCm, 90.0),
		MakePlace(TEXT("Gehweg_Nord"), 0, -1, SidewalkCm, -90.0),
		MakePlace(TEXT("Gehweg_Ost"), 1, 0, SidewalkCm, 0.0),
		MakePlace(TEXT("Gehweg_West"), -1, 0, SidewalkCm, 180.0),

		MakePlace(TEXT("Ecke_Suedost"), 1, 1, SidewalkCm, 45.0),
		MakePlace(TEXT("Ecke_Suedwest"), -1, 1, SidewalkCm, 135.0),
		MakePlace(TEXT("Ecke_Nordost"), 1, -1, SidewalkCm, -45.0),
		MakePlace(TEXT("Ecke_Nordwest"), -1, -1, SidewalkCm, -135.0),

		// Rechtsverkehr: Auf der inneren Spur liegt der Block rechts, die Fahrt geht im Uhrzeigersinn um ihn herum.
		MakePlace(TEXT("Strasse_Sued"), 0, 1, NearLaneCm, 180.0),
		MakePlace(TEXT("Strasse_Nord"), 0, -1, NearLaneCm, 0.0),
		MakePlace(TEXT("Strasse_Ost"), 1, 0, NearLaneCm, 90.0),
		MakePlace(TEXT("Strasse_West"), -1, 0, NearLaneCm, -90.0),

		MakePlace(TEXT("Kurve_Suedost"), 1, 1, RoadMiddleCm, -135.0),
		MakePlace(TEXT("Kurve_Suedwest"), -1, 1, RoadMiddleCm, -45.0),
		MakePlace(TEXT("Kurve_Nordost"), 1, -1, RoadMiddleCm, 135.0),
		MakePlace(TEXT("Kurve_Nordwest"), -1, -1, RoadMiddleCm, 45.0),

		MakePlace(TEXT("Gegenueber_Sued"), 0, 1, OuterSidewalkCm, -90.0),
		MakePlace(TEXT("Gegenueber_Nord"), 0, -1, OuterSidewalkCm, 90.0),
		MakePlace(TEXT("Hof"), 0, 0, 0.0, 0.0),
		MakePlace(TEXT("Fernblick"), 0, 1, DistantCm, -90.0),
	};
}
