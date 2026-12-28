// Zieht das Gelände an die Straßen heran: Unter Fahrbahn und Randstreifen liegt es knapp darunter, daneben läuft es als Böschung aus.

#pragma once

#include "CoreMinimal.h"

class UWorld;
class USLRoadSettings;
struct FSLJunctionRecord;
struct FSLRoadRecord;
struct FSLTerrainMaps;
struct FSLTerrainSpec;

/** Höhen in einem regelmäßigen Raster, Welt. Spalte = X, Zeile = Y. */
struct FSLHeightGrid
{
	int32 ColumnCount = 0;
	int32 RowCount = 0;

	/** Ort des ersten Punkts, er hat das kleinste X und Y. */
	FVector2D FirstPoint = FVector2D::ZeroVector;
	double SpacingCm = 100.0;

	TArray<double> HeightsCm;

	/** Stelle in FSLSurfaceTypes je Punkt. Leer, wenn nur die Höhe zählt. */
	TArray<uint8> Surfaces;
};

struct SLEDITOR_API FSLRoadTerrain
{
	/** Liefert die Zahl der geänderten Höhen. */
	static int32 Fit(FSLHeightGrid& Grid, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const USLRoadSettings& Settings);

	/** Für ein Gelände, das noch nicht in der Karte ist. Die Mitte liegt im Ursprung. */
	static int32 FitMaps(FSLTerrainMaps& Maps, const FSLTerrainSpec& Spec, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions,
		const USLRoadSettings& Settings);

	/** Für das Gelände der geöffneten Karte. Ändert nur Höhen, keine Bemalung. false mit Grund, wenn es kein Gelände gibt. */
	static bool FitLandscape(UWorld& World, TConstArrayView<FSLRoadRecord> Roads, TConstArrayView<FSLJunctionRecord> Junctions, const USLRoadSettings& Settings,
		int32& OutChangedCount, FString& OutProblem);
};
