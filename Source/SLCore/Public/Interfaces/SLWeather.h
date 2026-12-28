// Schnittstelle ISLWeather. Implementiert von Modul 023.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLWeather.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLWeather : public UInterface
{
	GENERATED_BODY()
};

/** Aktuelles Wetter und Wetterwünsche. */
class SLCORE_API ISLWeather
{
	GENERATED_BODY()

public:
	/** Aktueller Zustand samt laufendem Übergang. */
	virtual FSLWeatherState GetWeather() const = 0;

	/** Wechselt das Wetter in der angegebenen Zeit. Es bleibt so, bis ReleaseWeather es wieder freigibt. */
	virtual void RequestWeather(ESLWeather Weather, float TransitionSec) = 0;

	/** Beendet den letzten Wunsch: Das Wetter geht ohne Sprung in die Folge aus dem Klima über. */
	virtual void ReleaseWeather(float TransitionSec) = 0;
};
