// Einmessung beim ersten Start: Drei kurze Fahrten durch die Stadt, danach steht die passende Grafikstufe fest (Modul 030).
//
// Läuft von selbst, wenn das Spiel zum ersten Mal oder mit einer anderen Grafikkarte startet. Aus dem Menü: Begin().

#pragma once

#include "CoreMinimal.h"
#include "SLBenchmarkPicker.h"
#include "Subsystems/WorldSubsystem.h"

#include "SLBenchmark.generated.h"

class ACameraActor;
class ASLPerfRouteActor;
class USLGraphicsSettings;

/**
 * Tick ist nötig: Er bewegt die Kamera und liest nach jedem Bild die Zeit der Grafikkarte. Ohne laufende Einmessung kehrt er sofort zurück.
 */
UCLASS()
class SLRENDER_API USLBenchmark final : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual bool IsTickableWhenPaused() const override { return false; }

	/** Startet die Einmessung. false mit Log-Meldung, wenn Karte, Route oder Grafikkarte fehlen oder schon eine läuft. */
	bool Begin();

	/** Bricht ab. Es gilt wieder, was vorher eingestellt war. */
	void Cancel();

	bool IsRunning() const { return Picker.IsValid(); }

	/** Fortschritt für die Anzeige, 0 bis 1. */
	float GetProgress01() const;

	/** Zeit, unter der 99 von 100 Bildern liegen. Sortiert TimesMs. */
	static double GetPercentileMs(TArray<double>& TimesMs);

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	/** true, sobald alles da ist und das Spiel sich selbst einmessen soll. */
	bool ShouldStart() const;

	void BeginScene(double NowSec);
	void FinishScene(double NowSec);

	/** Übernimmt das Ergebnis und stellt Uhr, Wetter, Kamera und Eingabe zurück. */
	void Finish();
	void Restore();

	/** Alles, was die Bildrate begrenzt, muss beim Messen aus sein. */
	TMap<FName, FName> MakeTestChoices(ESLGraphicsPreset Preset) const;
	void ShowMessage(const FText& Text) const;

	UPROPERTY(Transient)
	TObjectPtr<USLGraphicsSettings> Settings;

	UPROPERTY(Transient)
	TObjectPtr<ASLPerfRouteActor> Path;

	UPROPERTY(Transient)
	TObjectPtr<ACameraActor> Camera;

	/** Dorthin geht der Blick danach zurück. */
	TWeakObjectPtr<AActor> OldView;

	/** Vorhanden, solange gemessen wird. */
	TUniquePtr<FSLBenchmarkPicker> Picker;

	/** Einstellungen des Spielers vor der Einmessung. */
	TMap<FName, FName> OldChoices;

	/** Stand der Weltuhr davor. Sie springt danach zurück, damit dem Spieler kein Tag fehlt. */
	TArray<uint8> OldClock;

	TArray<int32> SceneOrder;
	ESLGraphicsPreset ScenePreset = ESLGraphicsPreset::High;
	TArray<double> GpuTimesMs;
	TArray<double> FrameTimesMs;
	int32 SceneNumber = 0;
	double StartSec = 0.0;
	double SceneStartSec = 0.0;

	/** Es wird je Start der Karte nur einmal von selbst versucht. */
	bool bWasTried = false;
};
