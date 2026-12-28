// Rechnet auf der CPU dieselben Wolken, die M_VolumetricCloud zeichnet: Dichte an einem Ort und Sonnenlicht am Boden.
//
// Die Formeln stehen ein zweites Mal als HLSL in SLEditor/Private/SLSkyCode.h. Wer eine Seite ändert, ändert beide.
// Einziger Unterschied: Das feine Rauschen fehlt hier, es ändert nur die äußersten Meter der Ränder.

#pragma once

#include "CoreMinimal.h"

class USLCloudSettings;
struct FSLSkyState;

/** Eine Schicht mit fertig ausgerechneten Werten. */
struct SLRENDER_API FSLCloudLayerShape
{
	double BottomM = 0.0;
	double ThicknessM = 1.0;
	double DensityPerM = 0.0;
	double TileM = 1.0;

	/** Ab diesem Wert der Wetterkarte beginnt eine Wolke. 1 = keine. */
	double Edge01 = 1.0;

	/** Verschiebung durch den Wind in Kacheln, je Lage der Wetterkarte. Bleibt zwischen 0 und 1. */
	FVector2D OffsetA = FVector2D::ZeroVector;
	FVector2D OffsetB = FVector2D::ZeroVector;

	/** Farbkanal der Wetterkarte: 0 Rot, 1 Grün, 2 Blau. */
	int32 Channel = 0;

	/** Quellwolken mit flachem Boden, sonst dünne Schleier. */
	bool bTowers = false;
};

class SLRENDER_API FSLCloudField
{
public:
	enum ELayer : int32
	{
		Low,
		Middle,
		High,
		LayerCount
	};

	/** Die zweite Lage der Wetterkarte ist um dieses Verhältnis größer und um diesen Winkel gedreht. */
	static constexpr double SecondTileFactor = 1.618;
	static constexpr double SecondTurnRad = 0.6;

	/** Ab dieser Dichte gilt ein Ort als mitten in der Wolke. Dort liegt die Sicht unter 1 km. */
	static constexpr double InsideDensityPerM = 0.004;

	/** Settings muss so lange leben wie dieses Feld. */
	void SetState(const FSLSkyState& State, const USLCloudSettings& Settings);

	/** Schiebt alle Schichten in Windrichtung weiter. DirectionXY ist ein Einheitsvektor, SpeedMs gilt für die untere Schicht. */
	void Drift(const FVector2D& DirectionXY, double SpeedMs, double Seconds, const USLCloudSettings& Settings);

	/** Lichtschwächung je Meter an diesem Ort, 0 = klare Luft. Ort in cm. */
	double GetDensityPerM(const FVector& Location) const;

	/**
	 * Anteil des Sonnenlichts, der an diesem Punkt am Boden ankommt. Ort in cm, ToSun ist ein Einheitsvektor.
	 * Gilt für Sonne und Mond. 1 = freier Himmel, bei geschlossener Decke bleiben 15 %.
	 */
	double GetSunShare01(const FVector& Location, const FVector& ToSun) const;

	/** Mittelwert über die ganze Karte. Ändert sich nur mit Himmel und Sonnenstand, nicht mit dem Wind. */
	double GetMeanSunShare01(const FVector& ToSun) const;

	/** Verschiebung des Rauschens in Kacheln. Es zieht mit der unteren Schicht und steigt langsam, dadurch ändern Wolken ihre Form. */
	const FVector& GetNoiseOffset() const { return NoiseOffset; }

	const FSLCloudLayerShape& GetLayer(ELayer Layer) const { return Layers[Layer]; }

	/** Form einer Wolke in ihrer Höhe H01 (0 unten, 1 oben). Weather01 ist der Wert der Wetterkarte. Vor dem Rauschen. */
	static double GetShape01(const FSLCloudLayerShape& Layer, double Softness, double Weather01, double H01);

	/** Macht aus zwei gemittelten Lagen wieder gleichmäßig verteilte Werte. Sonst gäbe es fast nur halbe Bedeckung. */
	static double Even(double Mean01);

private:
	/** Wert der Wetterkarte über diesem Punkt, 0 bis 1. Ohne Karte 0,5. */
	double SampleWeather(const FSLCloudLayerShape& Layer, const FVector2D& PositionM) const;

	/** Grobes Rauschen an diesem Ort, 0 bis 1. 1 = mitten in einer Beule. Ohne Rauschen 0,5. */
	double SampleNoise(const FVector& PositionM) const;

	/** Lichtschwächung aus Form und Rauschen. */
	double GetDensityPerM(const FSLCloudLayerShape& Layer, double Weather01, double H01, double Noise01) const;

	double ToShare01(double OpticalDepth) const { return 1.0 - LightLoss01 * (1.0 - FMath::Exp(-OpticalDepth)); }

	FSLCloudLayerShape Layers[LayerCount];
	TConstArrayView<FColor> WeatherPixels;
	TConstArrayView<uint8> NoiseVoxels;
	double NoiseTileM = 1.0;
	FVector NoiseOffset = FVector::ZeroVector;
	double Softness01 = 0.3;
	double NoiseStrength01 = 0.5;
	double LightLoss01 = 0.0;
};
