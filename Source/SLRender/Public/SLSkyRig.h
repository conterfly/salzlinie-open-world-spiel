// Sonne, Mond, Sterne, Wolken, Himmelslicht und Dunst einer Karte. Als BP_SkyRig genau einmal je Karte.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "SLEventHandle.h"
#include "UObject/SoftObjectPtr.h"

#include "SLSkyRig.generated.h"

class UDirectionalLightComponent;
class UExponentialHeightFogComponent;
class USkyAtmosphereComponent;
class USkyLightComponent;
class USLCloudController;
class USLFallComponent;
class USLLightSettings;
class USLWeatherSubsystem;
class UStaticMeshComponent;
class UVolumetricCloudComponent;
struct FInstancedStruct;

/**
 * Folgt der Weltuhr (ISLWorldClock). Alle Werte kommen aus DA_LightSettings, die Lichtfarbe allein aus der Atmosphäre.
 * Wolken und Sternenhimmel beschreibt DA_CloudSettings, gesteuert von USLCloudController.
 * Im Spiel gibt USLWeatherSubsystem vor, welche Wolken, welcher Nebel und wie viel Regen zu sehen sind.
 *
 * Tick ist nötig, weil die Zeit jeden Frame weiterläuft und der Himmel ihr ohne Sprung folgen muss.
 */
UCLASS(Config = Game)
class SLRENDER_API ASLSkyRig : public AActor
{
	GENERATED_BODY()

public:
	ASLSkyRig();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	/** DA_LightSettings. Fehlt es, gelten mit einer Warnung im Log die Standardwerte der Klasse. */
	static const USLLightSettings& LoadSettings();

	/** Stellt den Himmel auf diesen Zeitpunkt, in Spielstunden seit Tag 0, 0 Uhr. */
	void ApplyTime(double TotalHours);

	/**
	 * Beleuchtungsstärke in Lux auf einer waagerechten Fläche unter freiem Himmel, im Mittel über die ganze Karte.
	 * Summe aus Sonne, Mond, Himmel und Sternen, wie die Komponenten gerade eingestellt sind. Wolken sind eingerechnet.
	 */
	UFUNCTION(BlueprintCallable, Category = "SL|Light")
	double GetGroundLux() const;

	/** Wie GetGroundLux, aber genau hier: im Schatten einer Wolke dunkler, in der Lücke heller. Ort in cm. */
	UFUNCTION(BlueprintCallable, Category = "SL|Light")
	double GetGroundLuxAt(const FVector& Location) const;

	/** Durchlässigkeit der Atmosphäre für dieses Licht am Boden, mit Farbe. */
	FLinearColor GetTransmittance(UDirectionalLightComponent& Light) const;

	/** Ort des Betrachters im letzten Bild. Fallback gilt vor dem ersten. */
	static FVector GetCamera(const UWorld& World, const FVector& Fallback);

	/** Einheitsvektor vom Boden zum Licht. */
	static FVector GetDirectionTo(const UDirectionalLightComponent& Light);

	UDirectionalLightComponent& GetSunLight() const { return *SunLight; }
	UDirectionalLightComponent& GetMoonLight() const { return *MoonLight; }
	UVolumetricCloudComponent& GetCloudLayer() const { return *CloudLayer; }
	UStaticMeshComponent& GetSkyDome() const { return *SkyDome; }
	UExponentialHeightFogComponent& GetHeightFog() const { return *HeightFog; }
	USLFallComponent& GetFall() const { return *Fall; }

	/** Himmelsbild wählen und abfragen. */
	UFUNCTION(BlueprintPure, Category = "SL|Sky")
	USLCloudController* GetClouds() const { return Clouds; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplySettings();

	/** Wolken, Nebel und Regen nach dem Wetter. Im Editor gibt es keins, dann bleibt das Bild aus ApplySettings. */
	void ApplyWeather(double Seconds, const FVector& Camera);

	/** Dichte, Höhe und Farbe des Dunstes. */
	void ApplyFog(const USLWeatherSubsystem& Weather);

	/** Zeitpunkt aus der Weltuhr. Ohne laufende Uhr gilt PreviewHour. */
	double ReadTotalHours() const;

	/** Ort des Betrachters im letzten Bild, im Spiel wie im Editor. */
	FVector ReadCamera() const;

	/** Sternenhimmel und Mondgesicht. Beide drehen sich stufenlos, sie werfen keine Schatten. */
	void ApplyNightSky(double TotalHours);

	/** Nur eins der beiden Lichter wirft Schatten, auch durch die Wolken. */
	void SelectShadowLight(bool bSun);

	void HandleHourChanged(FGameplayTag Tag, const FInstancedStruct& Payload);

	/** Atmosphäre und Himmelslicht für eins der beiden Gestirne. */
	double GetGroundLuxFrom(UDirectionalLightComponent& Light, const FVector* Location) const;

	/** Location nullptr = Mittelwert der Karte. */
	double SumGroundLux(const FVector* Location) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLLightSettings> SettingsAsset;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDirectionalLightComponent> SunLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDirectionalLightComponent> MoonLight;

	/** Sternenhimmel und Rest der tiefen Dämmerung, senkrecht von oben und ohne Schatten. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UDirectionalLightComponent> StarLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkyAtmosphereComponent> Atmosphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkyLightComponent> SkyLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Light", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UExponentialHeightFogComponent> HeightFog;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVolumetricCloudComponent> CloudLayer;

	/** Kugel mit Sternen um die ganze Karte. Zeichnet den Himmel hinter den Wolken, auch am Tag. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> SkyDome;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USLCloudController> Clouds;

	/** Regen und Sand um die Kamera. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SL|Sky", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USLFallComponent> Fall;

	/** Uhrzeit der Vorschau im Editor. Im Spiel gilt die Weltuhr. */
	UPROPERTY(EditAnywhere, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "24"))
	float PreviewHour = 12.0f;

	UPROPERTY(Transient)
	TObjectPtr<const USLLightSettings> Settings;

	/** Zuletzt gezeigter Stand von USLWeatherSubsystem::GetLookVersion. Dazwischen bleibt stehen, was sl.Sky.Set eingestellt hat. */
	uint32 ShownWeather = MAX_uint32;

	FSLEventHandle HourHandle;
};
