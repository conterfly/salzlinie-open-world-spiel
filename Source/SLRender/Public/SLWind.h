// Wie stark Wind an Pflanzen zerrt. Rechnet auf der CPU, damit Material und Test dieselbe Zahl benutzen.

#pragma once

#include "CoreMinimal.h"

struct SLRENDER_API FSLWind
{
	/** Stärkster Wind, den das Wetter schickt. Darüber neigt sich nichts weiter. */
	static constexpr double MaxSpeedMs = 25.0;

	/** Größte Auslenkung einer Baumspitze in cm: 0 bei Windstille, 15 bei 10 m/s, 60 bei 25 m/s. */
	static double GetTipCm(double SpeedMs);
};
