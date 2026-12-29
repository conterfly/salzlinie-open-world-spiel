// Ein Wasserkonto: Regen macht nass und füllt Pfützen, Sonne, Wärme und Wind trocknen. Reine Rechnung ohne Karte.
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

	/** Lässt Spielstunden vergehen. RainMm ist der Regen in dieser Zeit. LossShare: 1 in voller Sonne, im Schatten weniger. */
	void AdvanceSoil(double GameHours, double RainMm, double TemperatureC, double LossShare = 1.0);

	/** Die Fläche liegt ganz im Trockenen: Ein Rückstand aus sonnigen Minuten zählt ab jetzt nicht mehr. */
	void ForgetDryness();

	/** Nässe, höchstens 1. Unter 0 ist die Fläche schon länger trocken, das braucht FSLWaterAccounts zum Mischen von Sonne und Schatten. */
	double GetWet01() const { return Wet01; }

	/** Füllung der Pfützen, höchstens 1. Unter 0 wie bei GetWet01. */
	double GetFill01() const { return Fill01; }

	double GetSoilMm() const { return SoilMm; }

	/** 0 = alles grün, 1 = seit Wochen kein Wasser. */
	double GetDrought01() const { return Drought01; }

	/** Tiefe des Wassers über einer Senke. Zuerst steht es an den tiefsten Stellen. */
	static double GetDepthCm(double HollowCm, double Fill01);

	/** Nur für Debug-Befehle und Tests. */
	void SetWater(double NewWet01, double NewFill01);
	void SetSoil(double NewSoilMm, double NewDrought01);

	/** Schreibt oder liest den ganzen Stand. */
	void Serialize(FArchive& Ar);

	/** Tiefste Pfütze. Tiefere Senken zeigen auch nur so viel Wasser. */
	static constexpr double MaxPuddleCm = 3.0;

	/** Weiter unter 0 geht kein Konto. In voller Sonne trocknet es nie mehr als viermal so schnell wie im Schatten. */
	static constexpr double MinShare = -4.0;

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
