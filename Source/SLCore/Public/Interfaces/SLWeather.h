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

	/** Wechselt das Wetter in der angegebenen Zeit. */
	virtual void RequestWeather(ESLWeather Weather, float TransitionSec) = 0;
};
