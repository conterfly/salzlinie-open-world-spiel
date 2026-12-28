// Ein Himmelsbild in Zahlen: Wolken, ihre Farbe und wie viel Regen sie tragen.

#pragma once

#include "CoreMinimal.h"

#include "SLSkyState.generated.h"

/** Alle Werte lassen sich mischen. Das Wetter (023) blendet damit ohne Sprung von einem Bild zum nächsten. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLSkyState
{
	GENERATED_BODY()

	/** Alpha01 = 0 ergibt From, 1 ergibt To. */
	static FSLSkyState Blend(const FSLSkyState& From, const FSLSkyState& To, double Alpha01);

	/** Schreibt oder liest alle Werte, für den Spielstand. */
	void Serialize(FArchive& Ar);

	/** Bedeckung: Anteil des Himmels unter den dichten Wolken der unteren Schicht. 0 = wolkenlos, 1 = geschlossene Decke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0", ClampMax = "1"))
	float Coverage01 = 0.0f;

	/** Dünne Wolken der mittleren Schicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0", ClampMax = "1"))
	float MiddleCoverage01 = 0.0f;

	/** Schleierwolken der oberen Schicht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0", ClampMax = "1"))
	float HighCoverage01 = 0.0f;

	/** Lichtschwächung je Meter im Kern der unteren Wolken. Bei 0,04 kommt durch 100 m Wolke noch 2 % Licht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0.001", ClampMax = "0.2"))
	float DensityPerM = 0.04f;

	/** Höhe der größten unteren Wolken, von ihrer Unterseite aus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "100", ClampMax = "7000", Units = "m"))
	float TowerM = 900.0f;

	/** Farbe der Tröpfchen. Fast weiß, nur Sand ist braun. Grau werden Wolken allein durch ihren Schatten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky")
	FLinearColor Color = FLinearColor(0.98f, 0.98f, 0.98f);

	/** Regenanteil. Regenwolken schlucken mehr Licht und streuen den Rest öfter. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0", ClampMax = "1"))
	float Rain01 = 0.0f;
};
