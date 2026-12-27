// Gleicht Sprünge einer Höhe aus, z. B. an einer Stufe, ohne auf Hängen nachzuhinken.

#pragma once

#include "CoreMinimal.h"

struct FSLHeightBlend
{
	/**
	 * HeightCm: Höhe jetzt. ExpectedCm: Höhe, wenn der bisherige Boden einfach weiterginge.
	 * Nur der Unterschied beider wird über BlendSec verteilt. Auf einem gleichmäßigen Hang ist er 0.
	 */
	double Update(double DeltaTime, double HeightCm, double ExpectedCm, double BlendSec)
	{
		OffsetCm += ExpectedCm - HeightCm;
		OffsetCm *= FMath::Exp(-DeltaTime / BlendSec);
		return HeightCm + OffsetCm;
	}

	/** Noch nicht ausgeglichener Rest. */
	double OffsetCm = 0.0;
};
