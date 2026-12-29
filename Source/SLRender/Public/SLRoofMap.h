// Der Himmel über jeder Stelle rund um die Kamera: Dächer, unter denen es trocken bleibt, und Schatten, in denen es länger nass ist.

#pragma once

#include "CoreMinimal.h"
#include "SLSunExposure.h"
#include "SLWanderMap.h"

class UWorld;

/**
 * 64 x 64 m in Zellen von 50 cm. Rot ist die Höhe des höchsten festen Punkts, Grün, Blau und Alpha sagen, ob dort vormittags,
 * mittags und nachmittags die Sonne ankommt. Das Material rechnet genauso, siehe SLMaterialCode::Wetness.
 */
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

	/** Sonne auf einer Fläche mit dieser Neigung, samt Schatten von Häusern und Felsen. Außerhalb des Quadrats zählt nur die Neigung. */
	FSLSunExposure GetExposure(const FVector& Place, const FVector& Normal) const;

	/** 1 = ganz unter Dach, 0 = im Regen, am Rand auf 50 cm weich. Außerhalb des Quadrats 0. */
	double GetShelter01(const FVector& Place, const FVector& Normal) const;

	/**
	 * true, wenn ein Tropfen hier nicht hinkommt. Flight ist seine Flugrichtung: Bei Wind regnet es schräg unter die Dachkante.
	 * M_Precipitation und M_RainSplash rechnen genauso, siehe SLFxCode::Roof.
	 */
	bool IsRainBlocked(const FVector& Drop, const FVector& Flight) const;

	TSLWanderMap<FLinearColor>& GetMap() { return Map; }
	const TSLWanderMap<FLinearColor>& GetMap() const { return Map; }

private:
	void AddOpen(const FIntRect& Cells);

	/** Misst die Sonne für vier Zellen auf einmal, Schatten sind groß genug dafür. */
	void TraceSun(const UWorld& World, const FIntPoint& Cell, const FVector& Top);

	/** Mischt die vier nächsten Zellen. GetValue liest eine Zelle. */
	double Blend(const FVector2D& Place, TFunctionRef<double(const FLinearColor&)> GetValue) const;

	bool IsInside(const FVector2D& Place) const;

	TSLWanderMap<FLinearColor> Map;
	TArray<FIntPoint> Open;

	/** Höhe der Kamera. Die Strahlen beginnen weit darüber. */
	double ViewZ = 0.0;
};
