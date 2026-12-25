// Werte für Sonne, Mond, Nebel, Lumen und Belichtung. Asset: /Game/SL/Render/021_Beleuchtung/DA_LightSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLLightSettings.generated.h"

/** Ein Stützpunkt der Lux-Kurven. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLLightCurvePoint
{
	GENERATED_BODY()

	/** Höhe von Sonne oder Mond über dem Horizont. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "-90", ClampMax = "90"))
	float HeightDeg = 0.0f;

	/** Sonnenlicht außerhalb der Atmosphäre. Farbe und Abschwächung bis zum Boden rechnet SkyAtmosphere. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "3000000"))
	float SunLx = 0.0f;

	/** Licht des Vollmonds außerhalb der Atmosphäre. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "10"))
	float MoonLx = 0.0f;

	/** Sterne (0,002 lx) und Rest der tiefen Dämmerung bei dieser Sonnenhöhe. Dafür rechnet SkyAtmosphere zu grob. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1"))
	float NightLx = 0.0f;

	/** Himmelslicht am Boden je Lux außerhalb der Atmosphäre. Eigenschaft der Atmosphäre, dient nur zum Messen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "1"))
	float SkyShare01 = 0.0f;
};

/** Mondphase und Zeitpunkte zählen ab Spieltag 0, 0 Uhr. */
UCLASS(BlueprintType)
class SLRENDER_API USLLightSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Werte der Kurven bei dieser Höhe. Zwischen zwei Stützpunkten im Verhältnis, nicht in Schritten. */
	FSLLightCurvePoint SampleCurve(double HeightDeg) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Geografische Breite von Tidewall, nördlich positiv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sun", meta = (ClampMin = "-66", ClampMax = "66"))
	float LatitudeDeg = 33.0f;

	/** Tag im Jahr am Spieltag 0. 80 ist der 21. März, dann steht die Sonne mittags 57 Grad hoch. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sun", meta = (ClampMin = "1", ClampMax = "365"))
	int32 StartYearDay = 80;

	/** Solange die Sonne Schatten wirft, dreht sie sich in Schritten dieser Größe. Das schont die Virtual Shadow Maps. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sun", meta = (ClampMin = "0.001", ClampMax = "0.05"))
	float StepDeg = 0.05f;

	/** Scheinbarer Durchmesser von Sonne und Mond, bestimmt den Halbschatten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sun", meta = (ClampMin = "0", ClampMax = "5"))
	float SourceAngleDeg = 0.53f;

	/** Von Vollmond zu Vollmond, in Spieltagen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Moon", meta = (ClampMin = "1", ClampMax = "60"))
	float MoonPeriodDays = 28.0f;

	/** Mondalter am Spieltag 0, 0 Uhr. 0 ist Neumond. Mit 13 ist in der ersten Nacht um Mitternacht Vollmond. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Moon", meta = (ClampMin = "0", ClampMax = "60"))
	float MoonStartAgeDays = 13.0f;

	/** Aufsteigend nach HeightDeg. Kommt aus SourceData/021_Beleuchtung/SLLightCurve.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (SLRequired, TitleProperty = "HeightDeg"))
	TArray<FSLLightCurvePoint> Curve;

	/** Dichte am Boden. 0,001 halbiert die Sicht nach etwa 10 km. Wetter kommt mit Modul 026 dazu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fog", meta = (ClampMin = "0", ClampMax = "1"))
	float FogDensityFactor = 0.001f;

	/** Abnahme mit der Höhe. 0,05 halbiert die Dichte alle 200 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Fog", meta = (ClampMin = "0.001", ClampMax = "2"))
	float FogHeightFalloffFactor = 0.05f;

	/** Dunkelste Szene, auf die sich die Kamera noch einstellt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "-10", ClampMax = "20"))
	float MinEv100 = -4.0f;

	/** Hellste Szene, auf die sich die Kamera noch einstellt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "-10", ClampMax = "20"))
	float MaxEv100 = 16.0f;

	/** Lumen Final Gather Quality. Kleiner spart GPU-Zeit und rauscht mehr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lumen", meta = (ClampMin = "0.25", ClampMax = "2"))
	float FinalGatherQualityFactor = 1.0f;

	/** Lumen Reflection Quality. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lumen", meta = (ClampMin = "0.25", ClampMax = "2"))
	float ReflectionQualityFactor = 1.0f;

	/** Tempo, mit dem indirektes Licht einem Lichtwechsel folgt. 2 statt 1, damit es höchstens 0,5 s dauert. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Lumen", meta = (ClampMin = "0.5", ClampMax = "4"))
	float LightUpdateSpeedFactor = 2.0f;
};
