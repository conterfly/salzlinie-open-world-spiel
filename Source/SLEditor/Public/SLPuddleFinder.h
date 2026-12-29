// Rechnet aus, wo Regenwasser stehen bleibt: Jede Senke füllt sich, bis das Wasser an der niedrigsten Stelle ihres Rands abläuft.

#pragma once

#include "CoreMinimal.h"

struct FSLRoadRecord;
class USLRoadSettings;

/** Boden in einem regelmäßigen Raster, Zeile = Y, Spalte = X. */
struct FSLPuddleGround
{
	/** Keine Bodenart: Haus oder nichts gefunden. Dort steht das Wasser an wie an einer Wand. */
	static constexpr uint8 NoSurface = MAX_uint8;

	/** Nicht untersucht, z. B. weit neben der Straße. Dorthin läuft Wasser einfach ab. */
	static constexpr uint8 Outside = MAX_uint8 - 1;
	static constexpr float OutsideCm = -1000000.0f;

	int32 ColumnCount = 0;
	int32 RowCount = 0;

	/** Mitte der ersten Zelle, Welt. */
	FVector2D FirstPoint = FVector2D::ZeroVector;
	double SpacingCm = 25.0;

	TArray<float> HeightsCm;

	/** Stelle in FSLSurfaceTypes je Zelle oder NoSurface. */
	TArray<uint8> Surfaces;
};

/** Gerades Stück Fahrbahn. */
struct FSLPuddleRoad
{
	FVector2D Start = FVector2D::ZeroVector;
	FVector2D End = FVector2D::ZeroVector;

	/** Von der Mittellinie bis zum Rand. */
	double HalfWidthCm = 0.0;

	/** Spurmitten, nach rechts positiv. Links und rechts davon liegen die Rillen der Reifen. */
	TArray<double> LaneOffsetsCm;
};

struct SLEDITOR_API FSLPuddleFinder
{
	/** Tiefer wird keine Pfütze gezeigt, was tiefer ist, zählt so viel. */
	static constexpr double MaxHollowCm = 5.0;

	/** Kleinere Senken sind nur ein nasser Film. */
	static constexpr double MinHollowCm = 0.3;

	/** Unebenheit einer Bodenart in cm. 0 heißt: Wasser versickert, z. B. in Gras und Sand. */
	static double GetReliefCm(uint8 Surface);

	/** Mittellinien aller Straßen in kurzen geraden Stücken. */
	static TArray<FSLPuddleRoad> MakeRoads(TConstArrayView<FSLRoadRecord> Roads, const USLRoadSettings& Settings);

	/**
	 * Gibt dem glatten Boden seine kleinen Unebenheiten, das Quergefälle der Fahrbahn und Spurrillen.
	 * Die Straße sieht dadurch nicht anders aus, es zählt nur für das Wasser. Gleicher Ort, gleiches Ergebnis.
	 */
	static void AddRelief(FSLPuddleGround& Ground, TConstArrayView<FSLPuddleRoad> Roads);

	/** Tiefe der Senke je Zelle in cm. Am Rand des Rasters läuft das Wasser ab, deshalb braucht es dort etwas mehr Boden als gefragt. */
	static TArray<float> FindHollows(const FSLPuddleGround& Ground);
};
