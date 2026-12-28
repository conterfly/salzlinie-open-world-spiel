// Zufall für die Vegetation. Derselbe Ort liefert immer dieselben Zahlen, egal in welchem Kartenstück oder Thread.

#pragma once

#include "CoreMinimal.h"

/** Zahlenfolge einer Rasterzelle. */
struct SLWORLD_API FSLPlantDice
{
	FSLPlantDice(int32 CellX, int32 CellY, uint32 Salt);

	/** Nächste Zahl, 0 bis knapp unter 1. */
	double Next();

private:
	uint64 State;
};

/** Weiches Muster aus Flecken, z. B. Waldstücke und feuchte Senken. */
struct SLWORLD_API FSLPlantNoise
{
	/** 0 bis 1, im Mittel 0,5. PatchCm ist der Abstand zweier Flecken. */
	static double Get(const FVector2D& PlaceCm, double PatchCm, uint32 Salt);

	/** Schwelle, über der dieser Anteil der Fläche liegt. */
	static double FindLevel(double Share01, uint32 Salt);
};
