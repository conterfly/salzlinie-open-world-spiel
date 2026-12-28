// Zusammenhang zwischen Sicht und Dunst. Dieselbe Formel wie im Height Fog der Engine, damit Zahlen und Bild zusammenpassen.

#pragma once

#include "CoreMinimal.h"

struct SLRENDER_API FSLFogMath
{
	/**
	 * Der räumliche Nebel nimmt die Dichte als halbe Schwächung, der einfache rechnet mit Zweierpotenzen.
	 * Mit diesem Faktor (2 mal ln 2) sind beide gleich dicht.
	 */
	static constexpr double VolumeMatchFactor = 1.3862943611;

	/** FogDensity der Komponente, bei der in SightM Entfernung knapp 2 % Kontrast übrig sind. */
	static double GetDensity(double SightM);

	/** Restkontrast eines schwarzen Gegenstands auf gleicher Höhe, 0 bis 1. HeightM zählt ab der Höhe des Himmels-Actors. */
	static double GetContrast01(double Density, double FalloffFactor, double DistanceM, double HeightM = 0.0);
};
