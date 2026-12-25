// Sonne, Mond, Himmel, Himmelslicht und Dunst einer Karte. Als BP_SkyRig genau einmal je Karte.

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
class USLLightSettings;
struct FInstancedStruct;

/**
 * Folgt der Weltuhr (ISLWorldClock). Alle Werte kommen aus DA_LightSettings, die Lichtfarbe allein aus der Atmosphäre.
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
	 * Beleuchtungsstärke in Lux auf einer waagerechten Fläche unter freiem Himmel, ohne Wolken.
	 * Summe aus Sonne, Mond, Himmel und Sternen, wie die Komponenten gerade eingestellt sind.
	 */
	UFUNCTION(BlueprintCallable, Category = "SL|Light")
	double GetGroundLux() const;

	/** Durchlässigkeit der Atmosphäre für dieses Licht am Boden, mit Farbe. */
	FLinearColor GetTransmittance(UDirectionalLightComponent& Light) const;

	/** Einheitsvektor vom Boden zum Licht. */
	static FVector GetDirectionTo(const UDirectionalLightComponent& Light);

	UDirectionalLightComponent& GetSunLight() const { return *SunLight; }
	UDirectionalLightComponent& GetMoonLight() const { return *MoonLight; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ApplySettings();

	/** Zeitpunkt aus der Weltuhr. Ohne laufende Uhr gilt PreviewHour. */
	double ReadTotalHours() const;

	void HandleHourChanged(FGameplayTag Tag, const FInstancedStruct& Payload);

	/** Atmosphäre und Himmelslicht für eins der beiden Gestirne. */
	double GetGroundLuxFrom(UDirectionalLightComponent& Light) const;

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

	/** Uhrzeit der Vorschau im Editor. Im Spiel gilt die Weltuhr. */
	UPROPERTY(EditAnywhere, Category = "SL|Light", meta = (ClampMin = "0", ClampMax = "24"))
	float PreviewHour = 12.0f;

	UPROPERTY(Transient)
	TObjectPtr<const USLLightSettings> Settings;

	FSLEventHandle HourHandle;
};
