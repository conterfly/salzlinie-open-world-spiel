// Umrechnungen zwischen der Fahrdynamik (SI-Einheiten), der Engine (cm) und Chaos (kg, cm, s).

#pragma once

#include "CoreMinimal.h"

namespace SLVehicleUnits
{
	/** Erdbeschleunigung für die Auslegung von Federn und Reifen. In der Welt gilt die Schwerkraft der Engine. */
	inline constexpr double GravityMs2 = 9.81;
	inline constexpr double AirDensityKgM3 = 1.225;

	inline constexpr double CmPerM = 100.0;
	inline constexpr double KmhPerMs = 3.6;
	inline constexpr double KmhPerCmPerSec = KmhPerMs / CmPerM;
	inline constexpr double RpmPerRadS = 60.0 / UE_DOUBLE_TWO_PI;

	/** 1 N = 100 kg*cm/s² */
	inline constexpr double ChaosPerN = 100.0;

	/** 1 Nm = 10.000 kg*cm²/s². Gilt auch für die Trägheit von kg*m² in kg*cm². */
	inline constexpr double ChaosPerNm = 10000.0;
}
