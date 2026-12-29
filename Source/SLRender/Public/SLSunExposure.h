// Wie viel Sonne eine Stelle am Vormittag, mittags und am Nachmittag bekommt. Daraus folgt, wo es länger nass bleibt.

#pragma once

#include "CoreMinimal.h"

/** 1 = volle Sonne auf ebenem Boden, 0 = Schatten. Ein Hang zur Sonne hin bekommt mehr als 1. */
struct SLRENDER_API FSLSunExposure
{
	double Morning = 1.0;
	double Noon = 1.0;
	double Evening = 1.0;

	/** Mittlere Richtung zur Sonne in diesem Teil des Tages. 0 Vormittag, 1 Mittag, 2 Nachmittag. */
	static FVector GetSunDirection(int32 Part);
	static constexpr int32 PartCount = 3;

	/** Ohne Hindernisse, nur nach der Neigung der Fläche. Das Material rechnet genauso, siehe SLMaterialCode::Wetness. */
	static FSLSunExposure FromNormal(const FVector& Normal);

	/** Zu welchen Teilen des Tages der jetzige Stand der Sonne gehört. Die Summe ist 1. */
	static FSLSunExposure FromSun(const FVector& ToSun);

	FSLSunExposure operator*(const FSLSunExposure& Other) const { return { Morning * Other.Morning, Noon * Other.Noon, Evening * Other.Evening }; }
	double Dot(const FSLSunExposure& Other) const { return Morning * Other.Morning + Noon * Other.Noon + Evening * Other.Evening; }
};
