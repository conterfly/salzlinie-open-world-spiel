// Wetter des Spiels, Anbieter von ISLWeather: Wetterfolge aus dem Klima, weiche Übergänge, Böen und Blitze.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
#include "Interfaces/SLWeather.h"
#include "Math/RandomStream.h"
#include "SLSkyState.h"
#include "SLTypes.h"
#include "SLWeatherSequence.h"
#include "SLWeatherValues.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLWeatherSubsystem.generated.h"

class ASLLightning;
class USLClimateDef;
class USLWeatherSettings;

/** Wolken und Luft einer Wetterlage zusammen. */
struct FSLWeatherLook
{
	FSLSkyState Sky;
	FSLWeatherValues Values;

	/** 0 = Wind weht nach Osten, 90 = nach Süden. */
	double WindDeg = 0.0;
};

/**
 * Rechnet nur Werte. ASLSkyRig liest sie und stellt damit Wolken, Nebel und Regen ein.
 *
 * Tick ist nötig, weil Übergänge und Böen in jedem Bild ein Stück weitergehen. Alles läuft in echter Zeit:
 * Ein höherer Zeitfaktor der Uhr macht das Wetter nicht hektischer. Springt die Uhr vor, springt das Wetter mit.
 */
UCLASS(Config = Game)
class SLRENDER_API USLWeatherSubsystem final : public UTickableWorldSubsystem, public ISLWeather, public ISLSaveable
{
	GENERATED_BODY()

public:
	/** So viele Wetterlagen stehen im Voraus fest. */
	static constexpr int32 ForecastCount = 5;

	/** DA_WeatherSettings. Fehlt es, bleibt es mit einer Warnung im Log immer klar. */
	static const USLWeatherSettings& LoadSettings();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual FSLWeatherState GetWeather() const override;
	virtual void RequestWeather(ESLWeather Weather, float TransitionSec) override;
	virtual void ReleaseWeather(float TransitionSec) override;

	virtual FName GetSaveId() const override { return TEXT("Weather"); }
	virtual void WriteSave(FArchive& Ar) override;
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

	/** Klima ab dem nächsten Wetter, z. B. Region.PortHalden. */
	void SetRegion(FName RegionId);

	/** Lässt so viele Spielstunden Wetter auf einmal vergehen, z. B. beim Schlafen. Danach ist kein Übergang mehr offen. */
	void SkipHours(double Hours);

	/** Was gerade zu sehen ist, auch mitten im Übergang. */
	const FSLWeatherLook& GetLook() const { return Look; }

	/** Ändert sich mit jedem neuen Look. */
	uint32 GetLookVersion() const { return LookVersion; }

	/** Mittlerer Wind samt Böe in m/s, in Weltachsen. */
	FVector GetGustWindMs() const;

	/** Wind ohne Böen. Wolken sind zu träge, um ihnen zu folgen. */
	FVector GetMeanWindMs() const;

	/** Glühen eines Blitzes in den Wolken. ASLLightning setzt es in jedem Bild, ASLSkyRig zeichnet es. Ort in cm. */
	void SetFlash(const FVector& Place, double CdPerM2);
	const FVector& GetFlashPlace() const { return FlashPlace; }
	double GetFlashCdPerM2() const { return FlashCdPerM2; }

	/** true, solange ein Wunsch aus RequestWeather gilt. */
	bool IsForced() const { return bForced; }

	/** Regen seit Spielbeginn in mm, auf der Uhr des Spiels. Zählt auch, was beim Schlafen fällt. */
	double GetRainTotalMm() const { return RainTotalMm; }

	/** Echte Sekunden bis zum nächsten Wechsel der Folge. */
	double GetStayLeftSec() const { return StayLeftSec; }

	/** Die nächsten Wetterlagen in ihrer Reihenfolge. */
	TConstArrayView<FSLWeatherStep> GetForecast() const { return Forecast; }

	const FSLWeatherSequence& GetSequence() const { return Sequence; }

	/** Blitz in dieser Entfernung zur Kamera, der Donner folgt später. nullptr, wenn das Spiel gerade nicht läuft. */
	ASLLightning* StrikeLightning(double DistanceKm);

	/** Für Spieler mit lichtempfindlicher Epilepsie: kein Flackern, die Wolken glühen nur langsam auf. */
	void SetReduceFlashes(bool bReduce) { bReduceFlashes = bReduce; }
	bool IsReducingFlashes() const { return bReduceFlashes; }

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void RegisterService();

	/** Beginnt einen Übergang vom jetzigen Bild aus. */
	void StartBlend(ESLWeather Weather, double Seconds);
	void AdvanceBlend(double Seconds);

	/** Lässt die Folge weiterlaufen, auch während ein Wunsch gilt. true, wenn ein neues Wetter an der Reihe ist. */
	bool AdvanceSequence(double Seconds);

	/** Zieht nach, bis ForecastCount Wetterlagen feststehen. */
	void FillForecast();

	/** Regen in mm, der nach der Vorhersage in den nächsten Spielstunden fällt. */
	double GetForecastRainMm(double Hours) const;

	/** Gleicht einen Sprung der Weltuhr aus. */
	void FollowClock(double DeltaTime);

	void AdvanceLightning(double DeltaTime);
	void WriteWind() const;
	void SendChanged() const;

	/** Look einer Lage. Die Windrichtung wird bei jedem Aufruf neu gezogen. */
	FSLWeatherLook MakeLook(ESLWeather Weather);

	/** Spielstunden seit Tag 0. */
	double ReadTotalHours() const;

	/** Monat von 0 bis 11, so viele Spielstunden nach jetzt. */
	int32 GetMonth(double HoursAhead) const;

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLWeatherSettings> SettingsAsset;

	UPROPERTY(Config)
	bool bReduceFlashes = false;

	UPROPERTY(Transient)
	TObjectPtr<const USLWeatherSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<const USLClimateDef> Climate;

	FSLWeatherSequence Sequence;
	FRandomStream Random;

	/** Tag im Jahr, an dem das Spiel beginnt. */
	int32 StartYearDay = 1;
	FName RegionId;
	TArray<FSLWeatherStep> Forecast;

	/** Was die Folge gerade vorsieht. Ohne Wunsch ist das auch das Ziel. */
	ESLWeather Planned = ESLWeather::Clear;
	double StayLeftSec = 0.0;
	bool bForced = false;

	ESLWeather Current = ESLWeather::Clear;
	ESLWeather Target = ESLWeather::Clear;
	FSLWeatherLook From;
	FSLWeatherLook To;
	FSLWeatherLook Look;
	double BlendSec = 0.0;
	double BlendDoneSec = 0.0;
	uint32 LookVersion = 0;

	double RainTotalMm = 0.0;
	double GustClockSec = 0.0;
	double StrikeLeftSec = 0.0;
	FVector FlashPlace = FVector::ZeroVector;
	double FlashCdPerM2 = 0.0;

	/** Unter 0, solange die Uhr noch nicht gelesen wurde. */
	double LastTotalHours = -1.0;
};
