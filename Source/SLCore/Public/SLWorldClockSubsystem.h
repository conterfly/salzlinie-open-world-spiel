// Weltuhr des Spiels, Anbieter von ISLWorldClock. Ihr Stand gehört in den Spielstand (Modul 004).

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSaveable.h"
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
class SLCORE_API USLWorldClockSubsystem final : public UTickableWorldSubsystem, public ISLWorldClock, public ISLSaveable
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

	virtual FName GetSaveId() const override { return TEXT("WorldClock"); }
	virtual void WriteSave(FArchive& Ar) override;

	/** Stellt die Uhr auch zurück und meldet die geladene Stunde, damit sich alle Empfänger darauf einstellen. */
	virtual void ReadSave(FArchive& Ar, int32 Version) override;

	/** Spielstunden seit Tag 0, 0 Uhr. */
	double GetTotalGameHours() const { return TotalGameHours; }

	/** Spult die Uhr vor, z. B. beim Schlafen. Meldet jede volle Stunde dazwischen. */
	void AdvanceHours(double Hours);

	/** Spult zur nächsten passenden Uhrzeit vor. Nie zurück, damit kein Spieltag doppelt vorkommt. */
	void AdvanceToHour(double Hour);

	/** Übernimmt die Einstellungen und stellt die Uhr auf den Spielbeginn. */
	void ApplySettings(const USLClockSettings& Settings);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	void RegisterService();
	void SendHour(int64 TotalHour) const;

	/** Aus DefaultGame.ini. Fehlt das Asset, gelten die Standardwerte der Klasse. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLClockSettings> SettingsAsset;

	double TotalGameHours = 0.0;
	double RealSecondsPerDay = 0.0;
	double CurrentTimeScale = 1.0;
};
