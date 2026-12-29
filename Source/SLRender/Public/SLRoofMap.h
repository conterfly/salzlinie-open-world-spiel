// Höchster fester Punkt über jeder Stelle rund um die Kamera. Was tiefer liegt, bleibt bei Regen trocken.

#pragma once

#include "CoreMinimal.h"
#include "SLWanderMap.h"

class UWorld;

/** 64 x 64 m in Zellen von 50 cm. Das Material rechnet genauso, siehe SLMaterialCode::Shelter. */
class SLRENDER_API FSLRoofMap
{
public:
	static constexpr int32 PixelCount = 128;
	static constexpr double SizeCm = 6400.0;

	/** Hier ist noch nicht gemessen oder nichts im Weg: freier Himmel. */
	static constexpr float OpenSky = -1000000.0f;

	/** So weit vor der Fläche wird geprüft. Sonst stünde jede Hauswand unter ihrem eigenen Dach. */
	static constexpr double ProbeCm = 75.0;

	/** Was höchstens so viel höher ist, zählt nicht als Dach: Hänge, Bordsteine, Bänke. */
	static constexpr double SlackCm = 25.0;

	FSLRoofMap();

	/** Verschiebt das Quadrat und merkt sich neue Zellen zum Messen. */
	void MoveTo(const FVector& ViewLocation);

	/** Misst höchstens so viele offene Zellen mit Strahlen von oben. Liefert die Zahl der Strahlen. */
	int32 Trace(const UWorld& World, int32 MaxCount);

	/** Misst alles noch einmal, z. B. nach dem Bau oder Einsturz eines Dachs. */
	void Refresh();

	/** Zellen, die noch zu messen sind. */
	int32 GetOpenCount() const { return Open.Num(); }

	/** 1 = ganz unter Dach, 0 = im Regen, am Rand auf 50 cm weich. Außerhalb des Quadrats 0. */
	double GetShelter01(const FVector& Place, const FVector& Normal) const;

	TSLWanderMap<float>& GetMap() { return Map; }
	const TSLWanderMap<float>& GetMap() const { return Map; }

private:
	void AddOpen(const FIntRect& Cells);

	TSLWanderMap<float> Map;
	TArray<FIntPoint> Open;

	/** Höhe der Kamera. Die Strahlen beginnen weit darüber. */
	double ViewZ = 0.0;
};
