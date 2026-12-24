// Schnittstelle ISLWorldClock. Implementiert von Modul 002.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLWorldClock.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLWorldClock : public UInterface
{
	GENERATED_BODY()
};

/** Weltuhr: 24 Spielstunden dauern bei Zeitfaktor 1 genau 48 Minuten. */
class SLCORE_API ISLWorldClock
{
	GENERATED_BODY()

public:
	/** Stunde des Spieltags, 0 bis unter 24. */
	virtual float GetGameHour() const = 0;

	/** Fortlaufender Spieltag, beginnt bei 0. */
	virtual int32 GetGameDay() const = 0;

	/** Zeitfaktor 0 bis 60, wirkt ab dem nächsten Frame. 0 hält die Uhr an. */
	virtual void SetTimeScale(float TimeScale) = 0;
};
