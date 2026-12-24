// Weltuhr des Spiels, Anbieter von ISLWorldClock.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWorldClock.h"
#include "Subsystems/WorldSubsystem.h"
#include "UObject/SoftObjectPtr.h"

#include "SLWorldClockSubsystem.generated.h"

class USLClockSettings;

/**
 * Zählt die Spielzeit in double und sendet je voller Stunde SL.Event.Time.HourChanged.
 *
 * Tick ist nötig, weil die Zeit jeden Frame gleichmäßig weiterlaufen muss (Sonnenstand) und
 * Zeitfaktor, Zeitlupe und Pause sofort wirken sollen. Ein Timer könnte das nicht.
 */
UCLASS(Config = Game)
class SLCORE_API USLWorldClockSubsystem final : public UTickableWorldSubsystem, public ISLWorldClock
{
	GENERATED_BODY()

public:
	static constexpr float MaxTimeScale = 60.0f;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;

	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	virtual float GetGameHour() const override;
	virtual int32 GetGameDay() const override;
	virtual void SetTimeScale(float TimeScale) override;

	/** Spielstunden seit Tag 0, 0 Uhr. */
	double GetTotalGameHours() const { return TotalGameHours; }

	/** Übernimmt die Einstellungen und stellt die Uhr auf den Spielbeginn. */
	void ApplySettings(const USLClockSettings& Settings);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void RegisterService();

	/** Aus DefaultGame.ini. Fehlt das Asset, gelten die Standardwerte der Klasse. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLClockSettings> SettingsAsset;

	double TotalGameHours = 0.0;
	double RealSecondsPerDay = 0.0;
	double CurrentTimeScale = 1.0;
};
