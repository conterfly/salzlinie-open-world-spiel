// Grafikeinstellungen des Spielers: laden, prüfen, anwenden, speichern (Modul 030).
//
//   USLGraphicsSettings* Settings = USLGraphicsSettings::Get();
//   Settings->SetStep("Shadows", "Ultra");
//   Settings->ApplyChanges();                 Wirkt sofort und speichert
//   Settings->KeepVideoMode();                Nach einem Wechsel der Auflösung, sonst kehrt nach 15 s die alte zurück
//
// Eingetragen in Config/DefaultEngine.ini als GameUserSettingsClassName. Das Menü (Modul 098) braucht nur diese Klasse, nicht SLRender.
// Was es gibt und was es kostet, steht in USLQualityPresets.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "GameFramework/GameUserSettings.h"
#include "Graphics/SLGraphicsTypes.h"
#include "Templates/Function.h"
#include "UObject/SoftObjectPtr.h"

#include "SLGraphicsSettings.generated.h"

class USLQualityPresets;

/** Die Einstellungen gelten jetzt. */
DECLARE_MULTICAST_DELEGATE_OneParam(FSLGraphicsApplied, const class USLGraphicsSettings&);

UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class SLCORE_API USLGraphicsSettings : public UGameUserSettings
{
	GENERATED_BODY()

public:
	/** nullptr mit Log-Fehler, wenn die Klasse nicht in DefaultEngine.ini steht. */
	static USLGraphicsSettings* Get();

	static FSLGraphicsApplied& OnApplied();

	/** Name der Grafikkarte, für die Anzeige im Menü. Bei zwei Karten nimmt die Engine die schnellere. */
	static FString GetCardName();

	/** Eigener Speicher der Grafikkarte. 0, wenn unbekannt. */
	static double GetCardMemoryMB();

	/** Katalog für das Menü. Fehlt das Asset, ist er leer und es gelten die Einstellungen der Engine. */
	const USLQualityPresets& GetCatalog() const;

	/** Gewählte Stufe, auch wenn sie noch nicht angewendet ist. NAME_None bei der Auflösung und bei unbekannten Optionen. */
	FName GetStep(FName Option) const;

	/** false mit Log-Warnung, wenn es die Option oder die Stufe nicht gibt. Wirkt erst mit ApplyChanges. */
	bool SetStep(FName Option, FName Step);

	/** Custom, wenn die Auswahl zu keiner Stufe passt. */
	ESLGraphicsPreset GetPreset() const;
	void SetPreset(ESLGraphicsPreset Preset);

	/** Name der Option → Name der Stufe. */
	const TMap<FName, FName>& GetChoices() const { return Choices; }

	/** Wendet eine Auswahl zur Probe an, ohne sie zu speichern. Für Einmessung und Vorschaubilder. */
	void TryChoices(const TMap<FName, FName>& NewChoices);

	/** Auflösungen, die der Monitor des Spiels kann, die größte zuerst. */
	TArray<FIntPoint> GetResolutions() const;

	/** Wendet alles an. Eine neue Auflösung oder ein neuer Anzeigemodus ist erst mit KeepVideoMode gespeichert. */
	void ApplyChanges();

	/** Der Spieler behält die neue Auflösung. */
	void KeepVideoMode();

	/** Restzeit, in der KeepVideoMode kommen muss. 0, wenn nichts zu bestätigen ist. */
	float GetRevertSecondsLeft() const { return RevertSecondsLeft; }

	/** Lässt die Rückfrage weiterlaufen. Ruft das Spiel selbst auf, öffentlich nur für Tests. */
	void AdvanceRevert(float DeltaSeconds);

	/** true, wenn eine Auswahl erst nach einem Neustart gilt. */
	bool NeedsRestart() const;

	/** Geplanter Speicher der Auswahl auf der Grafikkarte. */
	double GetPlannedMemoryMB() const;

	/** Die Auswahl braucht mehr als 90 Prozent der Karte. */
	bool IsMemoryTight() const;

	/** Erwartete Rechenzeit der Auswahl auf dem Zielsystem, für die Kostenanzeige. */
	double GetPlannedGpuMs() const;

	/** Bildpunkte auf dem Schirm mit der gewählten Auflösung. */
	double GetScreenPixelCount() const;

	/** true vor der ersten Einmessung und nach dem Einbau einer anderen Grafikkarte. */
	bool NeedsBenchmark() const;

	/** Übernimmt die Stufe der Einmessung, passt sie an den Speicher der Karte an, wendet sie an und speichert. */
	void FinishBenchmark(ESLGraphicsPreset Preset);

	virtual void SetToDefaults() override;
	virtual void LoadSettings(bool bForceReload = false) override;
	virtual void SaveSettings() override;
	virtual void ApplyNonResolutionSettings() override;

	/** Ruft die Engine auf. Während der Rückfrage ohne Wirkung, der Spieler bestätigt mit KeepVideoMode. */
	virtual void ConfirmVideoMode() override;

protected:
	/** Schickt Auflösung und Anzeigemodus an das Fenster. */
	virtual void SendVideoMode();

private:
	bool HasNewVideoMode() const;

	/** Schreibt die Auswahl in die Felder der Engine: Skalierungsgruppen, Hochrechnung, VSync, Bildgrenze, HDR. */
	void WriteEngineFields();

	/** Setzt die Konsolenvariablen, die zu keiner Skalierungsgruppe gehören. */
	void ApplyVariables() const;

	/** Ruft Visit(Name, Wert, bRestart) für jede Variable der Auswahl auf. */
	void ForEachVariable(TFunctionRef<void(const FString&, const FString&, bool)> Visit) const;

	bool TickRevert(float DeltaSeconds);

	/** Aus DefaultGame.ini. */
	static TSoftObjectPtr<USLQualityPresets> FindCatalog();

	/** Gespeicherte Auswahl. Anzeigemodus und Auflösung stehen in den Feldern der Engine, weil auch Alt+Enter sie ändert. */
	UPROPERTY(Config)
	TMap<FName, FName> Choices;

	/** Karte, auf der zuletzt gemessen wurde. */
	UPROPERTY(Config)
	FString BenchmarkCard;

	UPROPERTY(Transient)
	mutable TObjectPtr<const USLQualityPresets> Catalog;

	float RevertSecondsLeft = 0.0f;
};
