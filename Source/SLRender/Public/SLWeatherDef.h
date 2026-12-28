// Eine Wetterlage als Asset, z. B. DA_Weather_Rain. Zahlen aus SourceData/023_Wetter/SLWeatherDef.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLWeatherValues.h"

#include "SLWeatherDef.generated.h"

class USLSkyDef;

/** Je Wert von ESLWeather gibt es genau eine Lage mit demselben Namen. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Weather"))
class SLRENDER_API USLWeatherDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Wolken zu dieser Lage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (SLRequired))
	TObjectPtr<USLSkyDef> Sky;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather")
	FSLWeatherValues Values;
};
