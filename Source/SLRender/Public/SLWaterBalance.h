// Wasserbilanz: Regen macht nass und füllt Pfützen, Sonne, Wärme und Wind trocknen. Reine Rechnung ohne Karte.
//
// Nässe und Pfützen rechnen in echten Sekunden, das Wasser im Boden in Spielstunden. So dauert ein Schauer
// ein paar Minuten, eine Dürre aber Wochen im Spiel.

#pragma once

#include "CoreMinimal.h"

class USLWetnessSettings;

/** Was die Luft über einer nassen Fläche tut. */
struct FSLDryingAir
{
	double GroundLux = 0.0;
	double TemperatureC = 20.0;
	double WindMs = 3.0;
};

class SLRENDER_API FSLWaterBalance
{
public:
	explicit FSLWaterBalance(const USLWetnessSettings& Settings);

	/** Lässt echte Sekunden vergehen. */
	void Advance(double Seconds, double RainMmH, const FSLDryingAir& Air);

	/** Lässt Spielstunden vergehen. RainMm ist der Regen in dieser Zeit. */
	void AdvanceSoil(double GameHours, double RainMm, double TemperatureC);

	/** Nässe einer offenen Fläche, 0 bis 1. */
	double GetWet01() const { return Wet01; }

	/** Füllung der Pfützen, 0 bis 1. */
	double GetFill01() const { return Fill01; }

	double GetSoilMm() const { return SoilMm; }

	/** 0 = alles grün, 1 = seit Wochen kein Wasser. */
	double GetDrought01() const { return Drought01; }

	/** Tiefe des Wassers über einer Senke. Zuerst steht es an den tiefsten Stellen. */
	double GetDepthCm(double HollowCm) const;

	/** Nur für Debug-Befehle und Tests. */
	void SetWater(double NewWet01, double NewFill01);
	void SetSoil(double NewSoilMm, double NewDrought01);

	/** Schreibt oder liest den ganzen Stand. */
	void Serialize(FArchive& Ar);

	/** Tiefste Pfütze. Tiefere Senken zeigen auch nur so viel Wasser. */
	static constexpr double MaxPuddleCm = 3.0;

private:
	/** Anteil je Sekunde bei Regen. */
	double GetWetPerSec(double RainMmH) const;

	/** Anteil je Sekunde ohne Regen. */
	double GetDryPerSec(const FSLDryingAir& Air) const;

	/** DA_WetnessSettings lebt länger als die Bilanz, der Besitzer hält es fest. */
	const USLWetnessSettings* Settings;

	double Wet01 = 0.0;
	double Fill01 = 0.0;
	double SoilMm = 0.0;
	double Drought01 = 0.0;
};
