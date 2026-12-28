// Ersatz für ISLWeather, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWeather.h"
#include "UObject/Object.h"

#include "SLNullWeather.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullWeather final : public UObject, public ISLWeather
{
	GENERATED_BODY()

public:
	// Klar, windstill, 20 Grad.
	virtual FSLWeatherState GetWeather() const override { return FSLWeatherState(); }

	virtual void RequestWeather(ESLWeather Weather, float TransitionSec) override {}

	virtual void ReleaseWeather(float TransitionSec) override {}
};
