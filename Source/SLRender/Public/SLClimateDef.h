// Klima einer Region: wie oft welches Wetter ist und wie warm es ist, je Monat. Zahlen aus SourceData/023_Wetter

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLTypes.h"

#include "SLClimateDef.generated.h"

/** Ein Monat. Die acht Anteile ergeben zusammen 100 Prozent der Zeit. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLClimateMonth
{
	GENERATED_BODY()

	/** 0 bis 100. 0 heißt: Dieses Wetter gibt es hier in diesem Monat nie. */
	float GetPct(ESLWeather Weather) const;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float ClearPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float FairPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float CloudyPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float OvercastPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float FogPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float RainPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float ThunderstormPct = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "100"))
	float SandstormPct = 0.0f;

	/** Mittel aus Tag und Nacht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "-40", ClampMax = "50"))
	float MeanC = 15.0f;

	/** Unterschied zwischen der kältesten Stunde um 3 Uhr und der wärmsten um 15 Uhr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (ClampMin = "0", ClampMax = "40"))
	float DayRangeC = 8.0f;
};

/** Welches Wetter auf welches folgt, rechnet FSLWeatherSequence aus diesen Anteilen aus. Dadurch stimmen sie auf Dauer genau. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Climate"))
class SLRENDER_API USLClimateDef : public USLDefinition
{
	GENERATED_BODY()

public:
	static constexpr int32 MonthCount = 12;

	/** Month von 0 (Januar) bis 11. */
	const FSLClimateMonth& GetMonth(int32 Month) const;

	/** Temperatur im Schatten ohne Einfluss des Wetters. */
	double GetTemperatureC(int32 Month, double Hour) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Regionen mit diesem Klima, z. B. Region.PortHalden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate")
	TArray<FName> RegionIds;

	/** Januar bis Dezember. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Climate", meta = (SLRequired))
	TArray<FSLClimateMonth> Months;
};
