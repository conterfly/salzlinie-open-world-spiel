// Rechnen mit Stickwerten, ohne Zustand.

#pragma once

#include "CoreMinimal.h"

struct FSLInputTuning;

namespace SLInputMath
{
	/**
	 * Runde Totzone mit Antwortkurve, die Richtung bleibt erhalten.
	 * Am Rand der Totzone beginnt der Wert bei 0, bei vollem Ausschlag ist er 1.
	 */
	SLCORE_API FVector2D ApplyStickResponse(const FVector2D& Raw, const FSLInputTuning& Tuning);
}
