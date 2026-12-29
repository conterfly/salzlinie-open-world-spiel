// Schnittstelle ISLGroundTracks. Implementiert von Modul 026.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLGroundTracks.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLGroundTracks : public UInterface
{
	GENERATED_BODY()
};

/** Reifen und Schuhe melden hier, wo sie den Boden berühren. Der Anbieter entscheidet, was man davon sieht. */
class SLCORE_API ISLGroundTracks
{
	GENERATED_BODY()

public:
	/** Ein Reifen ist seit der letzten Meldung von From nach To gerollt, Weltposition in cm. Slip01: 0 = rollt, 1 = blockiert oder dreht durch. */
	virtual void AddTire(const FVector& From, const FVector& To, float WidthCm, float Slip01) = 0;

	/** Ein Schuh setzt auf. Forward ist die Richtung der Zehen. */
	virtual void AddFootprint(const FVector& Place, const FVector& Forward, float LengthCm, bool bLeft) = 0;
};
