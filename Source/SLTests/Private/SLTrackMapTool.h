// Legt die Teststrecke L_Test_010 an: 70 Straßenblöcke in einer Reihe, dazwischen gut 10 km gerade Straße, mit den Rastern von Modul 010.
//
// Konsolenbefehl im Editor: sl.Map.CreateTrack
// Mit „sl.Map.CreateTrack Quit“ beendet sich der Editor danach selbst, so ruft ihn Tools/CreateMap.ps1 auf.

#pragma once

#include "CoreMinimal.h"
#include "SLBuildingTypes.h"

class UWorld;

struct FSLTrackMapTool
{
	static constexpr const TCHAR* MapPackageName = TEXT("/Game/SL/Core/008_Automatische-Tests/Testkarten/L_Test_010");

	/** Gemessene Strecke (Modul 010). */
	static constexpr double LengthCm = 1000000.0;

	/** Ein Block mit seiner Straße ringsum. */
	static constexpr double PitchCm = FSLStreetDims::BlockLengthCm + 2.0 * (2.0 * FSLStreetDims::SidewalkWidthCm + FSLStreetDims::RoadWidthCm);

	/** Blöcke in einer Reihe, 400 m länger als die Strecke. */
	static constexpr int32 BlockCount = static_cast<int32>((LengthCm + 40000.0) / PitchCm) + 1;

	/** Punkt in 1,5 m Höhe auf der Mitte der Fahrbahn. 0 ist der Anfang im Westen, 1 das Ende im Osten. */
	static FVector GetLocation(double Share01);

#if WITH_EDITOR
	/** Stellt alles in eine leere Karte. false mit Grund, wenn etwas fehlt. */
	static bool Fill(UWorld& World, FString& OutProblem);
#endif
};
