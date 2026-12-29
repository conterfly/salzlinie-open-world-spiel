// Eine Szene der Einmessung, eine Zeile in SourceData/030_Grafikeinstellungen/SLBenchmarkScene.csv.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"

#include "SLBenchmarkScene.generated.h"

USTRUCT(BlueprintType)
struct SLCORE_API FSLBenchmarkScene
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (SLRequired))
	FName Name;

	/** Uhrzeit im Spiel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "0", ClampMax = "23.99"))
	float StartHour = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark")
	ESLWeather Weather = ESLWeather::Clear;

	/** Hier beginnt die Fahrt auf der Messroute. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "0", ClampMax = "1"))
	float RouteStart01 = 0.0f;

	/** Last im Vergleich zur schwersten Szene, die 1 hat. [PRÜFEN] mit sl.Graphics.Benchmark: Dort stehen die drei Zeiten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Benchmark", meta = (ClampMin = "0.1", ClampMax = "1"))
	float LoadFactor = 1.0f;
};
