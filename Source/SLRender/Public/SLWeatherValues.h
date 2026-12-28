// Eine Wetterlage in Zahlen, ohne Wolken. Die Wolken stehen in FSLSkyState.

#pragma once

#include "CoreMinimal.h"

#include "SLWeatherValues.generated.h"

/** Alle Werte lassen sich mischen, deshalb wechselt das Wetter ohne Sprung. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLWeatherValues
{
	GENERATED_BODY()

	/** Alpha01 = 0 ergibt From, 1 ergibt To. Die Sicht ändert sich dabei in gleichen Verhältnissen, sonst wäre Nebel schlagartig da. */
	static FSLWeatherValues Blend(const FSLWeatherValues& From, const FSLWeatherValues& To, double Alpha01);

	/** Schreibt oder liest alle Werte, für den Spielstand. */
	void Serialize(FArchive& Ar);

	/** Niederschlag in mm je Stunde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0", ClampMax = "100"))
	float RainMmH = 0.0f;

	/** Mittlerer Wind in m/s, Böen kommen dazu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0", ClampMax = "25"))
	float WindMs = 2.0f;

	/** In dieser Entfernung sind noch 2 % des Kontrasts übrig. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "10", ClampMax = "100000", Units = "m"))
	float SightM = 20000.0f;

	/** Abnahme des Dunstes mit der Höhe. 0,05 halbiert ihn alle 200 m, 0,2 alle 50 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0.001", ClampMax = "2"))
	float FogFalloffFactor = 0.05f;

	/** Farbe der Luft. Weiß = Farbe des Himmels, Sand macht sie braun. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather")
	FLinearColor AirColor = FLinearColor::White;

	/** Wärmer oder kälter als der Monat im Mittel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "-20", ClampMax = "20"))
	float OffsetC = 0.0f;

	/** Sand in der Luft, 1 = voller Sandsturm. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float Dust01 = 0.0f;

	/** Gewitter. Ab 0,5 schlagen Blitze ein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Weather", meta = (ClampMin = "0", ClampMax = "1"))
	float Storm01 = 0.0f;
};
