// Entscheidet, welche Berührung ein Aufprall ist. Zwei Autos, die aneinander kleben, melden sich nur einmal.

#pragma once

#include "Containers/Map.h"
#include "CoreMinimal.h"
#include "UObject/ObjectKey.h"

class SLVEHICLE_API FSLImpactFilter
{
public:
	/** Langsamere Berührungen sind kein Aufprall (Modul 041, Ablauf 8). */
	static constexpr double MinSpeedKmh = 5.0;

	/** true, wenn dieser Aufprall gemeldet werden soll. SpeedKmh ist das Tempo aufeinander zu. */
	bool Accept(const UObject* Other, double SpeedKmh, double TimeSec);

private:
	struct FImpact
	{
		double TimeSec = 0.0;
		double SpeedKmh = 0.0;
	};

	/** Letzte Meldung je Gegner. */
	TMap<FObjectKey, FImpact> Recent;
};
