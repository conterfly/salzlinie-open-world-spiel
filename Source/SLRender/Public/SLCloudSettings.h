// Aufbau der drei Wolkenschichten, Kosten und Sternenhimmel. Asset: /Game/SL/Render/022_Himmel-und-Wolken/DA_CloudSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLCloudSettings.generated.h"

class UMaterialInterface;
class UMaterialParameterCollection;
class UStaticMesh;
class USLSkyDef;

/** Lage und Größe einer Wolkenschicht. Wie viel Himmel sie bedeckt, steht in FSLSkyState. */
USTRUCT(BlueprintType)
struct SLRENDER_API FSLCloudLayer
{
	GENERATED_BODY()

	FSLCloudLayer() = default;
	FSLCloudLayer(float InBottomM, float InTileKm, float InSpeedFactor) : BottomM(InBottomM), TileKm(InTileKm), SpeedFactor(InSpeedFactor) {}

	/** Unterseite über dem Meeresspiegel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "200", ClampMax = "12000", Units = "m"))
	float BottomM = 1500.0f;

	/** Kantenlänge der Wetterkarte. Größer heißt größere Wolken. Eine zweite, gedrehte Lage verhindert sichtbare Wiederholung. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "4", ClampMax = "200", Units = "km"))
	float TileKm = 24.0f;

	/** Tempo im Vergleich zur unteren Schicht. Weiter oben weht es stärker, aber nie über MaxSpeedKmh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (ClampMin = "0.5", ClampMax = "4"))
	float SpeedFactor = 1.0f;
};

UCLASS(BlueprintType)
class SLRENDER_API USLCloudSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Kantenlänge der Wetterkarte in Bildpunkten. */
	static constexpr int32 WeatherSize = 256;

	/** Kantenlänge von NoiseVoxels. */
	static constexpr int32 NoiseSize = 64;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Dichte Wolken. Ihre Höhe und Dichte kommen aus dem Himmelsbild. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers")
	FSLCloudLayer Low = FSLCloudLayer(1500.0f, 24.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers")
	FSLCloudLayer Middle = FSLCloudLayer(4000.0f, 16.0f, 1.3f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers", meta = (ClampMin = "100", ClampMax = "3000", Units = "m"))
	float MiddleThicknessM = 500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers", meta = (ClampMin = "0.0001", ClampMax = "0.05"))
	float MiddleDensityPerM = 0.004f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers")
	FSLCloudLayer High = FSLCloudLayer(8000.0f, 40.0f, 1.6f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers", meta = (ClampMin = "100", ClampMax = "3000", Units = "m"))
	float HighThicknessM = 700.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Layers", meta = (ClampMin = "0.0001", ClampMax = "0.05"))
	float HighDensityPerM = 0.0006f;

	/** Breite des Übergangs vom Rand zum Kern einer Wolke, in Bedeckung gemessen. Kleiner als 0,2 lässt das Licht beim Wetterwechsel springen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shape", meta = (ClampMin = "0.1", ClampMax = "0.6"))
	float EdgeSoftness01 = 0.5f;

	/** So stark frisst das Rauschen die Ränder an. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shape", meta = (ClampMin = "0", ClampMax = "0.9"))
	float NoiseStrength01 = 0.85f;

	/** Größe einer Kachel des groben Rauschens. Das feine ist achtmal kleiner. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shape", meta = (ClampMin = "1", ClampMax = "20", Units = "km"))
	float NoiseTileKm = 4.8f;

	/** Zug der unteren Schicht bei Windstille. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "0", ClampMax = "60"))
	float MinSpeedKmh = 5.0f;

	/** Zug der unteren Schicht bei 25 m/s Wind am Boden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Wind", meta = (ClampMin = "5", ClampMax = "60"))
	float MaxSpeedKmh = 60.0f;

	/** So viel Sonnenlicht nimmt eine geschlossene Decke weg. In der Engine heißt das Cloud Shadow On Surface Strength. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shadow", meta = (ClampMin = "0", ClampMax = "1"))
	float LightLoss01 = 0.85f;

	/** Umkreis der Wolkenschatten. Bei 15 km ist ein Bildpunkt der Schattenkarte 59 m groß, gefiltert ist der Rand rund 100 m weich. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shadow", meta = (ClampMin = "2", ClampMax = "150", Units = "km"))
	float ShadowRadiusKm = 15.0f;

	/** Weiter weg zeichnet die Engine keine Wolken mehr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "10", ClampMax = "300", Units = "km"))
	float TraceDistanceKm = 80.0f;

	/** Cloud Tracing > View Sample Count Scale. Kleiner spart GPU-Zeit und rauscht mehr. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0.05", ClampMax = "4"))
	float ViewSampleFactor = 0.8f;

	/** Shadow View Sample Count Scale: Messpunkte in Richtung Sonne je Messpunkt im Bild. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0.05", ClampMax = "4"))
	float ShadowSampleFactor = 0.4f;

	/** Spiegelungen und Himmelslicht brauchen weniger. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Cost", meta = (ClampMin = "0.05", ClampMax = "4"))
	float ReflectionSampleFactor = 0.2f;

	/** Sichtweite mitten in einer Wolke. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Inside", meta = (ClampMin = "10", ClampMax = "500", Units = "m"))
	float InsideSightM = 50.0f;

	/** So lange dauert es vom Rand der Wolke bis zu dieser Sichtweite. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Inside", meta = (ClampMin = "0.1", ClampMax = "5", Units = "s"))
	float InsideSec = 0.5f;

	/** Sichtbarer Durchmesser des Mondes. Echt sind 0,53 Grad, auf dem Bildschirm wirkt das zu klein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Night", meta = (ClampMin = "0.53", ClampMax = "5", Units = "deg"))
	float MoonSizeDeg = 1.1f;

	/** Leuchtdichte des Vollmonds. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Night", meta = (ClampMin = "1", ClampMax = "20000"))
	float MoonCdPerM2 = 4000.0f;

	/** Heller als das Vielfache von Weiß wird der Mond nicht. Sonst wäre er nachts nur ein Fleck ohne Krater. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Night", meta = (ClampMin = "0.5", ClampMax = "50"))
	float MoonMaxWhiteFactor = 2.5f;

	/** Leuchtdichte eines Sterns der Größe 0. 1 entspricht der Natur, auf 0,1 Grad verteilt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Night", meta = (ClampMin = "0", ClampMax = "100"))
	float StarCdPerM2 = 1.0f;

	/** Leuchtdichte der hellsten Stelle der Milchstraße. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Night", meta = (ClampMin = "0", ClampMax = "1"))
	float MilkyWayCdPerM2 = 0.004f;

	/** Gilt beim Start der Karte, bis das Wetter (023) ein anderes Bild wählt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Assets", meta = (SLRequired))
	TObjectPtr<USLSkyDef> StartSky;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Assets", meta = (SLRequired))
	TObjectPtr<UMaterialInterface> CloudMaterial;

	/** MPC_Sky. Alle Werte, die Wolken und Sternenhimmel lesen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Assets", meta = (SLRequired))
	TObjectPtr<UMaterialParameterCollection> SkyParams;

	/** Kugel um die ganze Karte mit Sternen, Halbmesser 1 m. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Assets", meta = (SLRequired))
	TObjectPtr<UStaticMesh> DomeMesh;

	/** Halbmesser des Sternenhimmels in der Karte. Muss größer sein als alles, was man sehen kann. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Assets", meta = (ClampMin = "100", ClampMax = "10000", Units = "km"))
	float DomeRadiusKm = 1000.0f;

	/** Dieselben Bildpunkte wie in T_WeatherMap, damit die CPU an jeder Stelle weiß, was die Grafikkarte zeichnet. */
	UPROPERTY()
	TArray<FColor> WeatherPixels;

	/** T_CloudShape in halber Auflösung, X läuft am schnellsten. Damit weiß die CPU, wo eine Kamera wirklich in der Wolke steckt. */
	UPROPERTY()
	TArray<uint8> NoiseVoxels;
};
