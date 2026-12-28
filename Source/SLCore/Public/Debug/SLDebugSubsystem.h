// Debug-Werkzeuge im laufenden Spiel: Menü (F1), Leistungsanzeige, Teleport, Eingabe-Rekorder und Fehlerbericht.
// Im Shipping-Build entsteht dieses Subsystem nicht.

#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Debug/SLBugReport.h"
#include "Debug/SLDebugTeleporter.h"
#include "Perf/SLBudgetCsv.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SharedPointer.h"
#include "Templates/UniquePtr.h"
#include "UObject/SoftObjectPtr.h"

#include "SLDebugSubsystem.generated.h"

class ASLPlayerController;
class FSLBudgetOverlay;
class FSLDebugInputProcessor;
class SSLBudgetPanel;
class SSLDebugMenu;
class UCheatManager;
class USLDebugTeleports;
class USLInputRecorder;

UCLASS(Config = Game)
class SLCORE_API USLDebugSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	USLDebugSubsystem();

	/** nullptr im Shipping-Build und ohne laufendes Spiel. */
	static USLDebugSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Führt eine Konsolenzeile aus und merkt sie sich für das Menü. Ergebnis: was der Befehl ins Log schreibt. */
	TArray<FString> RunCommand(const FString& Line);

	// ---- Menü und Anzeige ----

	void ToggleMenu();
	bool IsMenuOpen() const { return Menu.IsValid(); }

	void ShowOverlay(bool bShow);
	bool IsOverlayShown() const { return Overlay.IsValid(); }

	/** Messlauf: schaltet Menü, Anzeige, Rekorder, Bildschirmtexte und alle Schalter sl.*.Debug aus. false stellt nur Rekorder und Texte wieder her. */
	void SetMeasuring(bool bInMeasuring);
	bool IsMeasuring() const { return bMeasuring; }

	// ---- Orte ----

	/** Nie nullptr. Ohne Asset ist die Liste leer. */
	const USLDebugTeleports& GetTeleports() const { return *Teleports; }

	/** Kurzer Name der offenen Karte, z. B. L_M1. */
	FName GetMapName() const;

	/** Setzt den Spieler um, sobald das Ziel geladen ist. */
	void TeleportTo(const FVector& Location, const FRotator& View);
	const FSLDebugTeleporter& GetTeleporter() const { return Teleporter; }

	// ---- Eingaben und Bericht ----

	USLInputRecorder& GetRecorder() const { return *Recorder; }
	FSLBugReport& GetReport() { return Report; }

	/** Beginnt einen Fehlerbericht. Das Menü geht dafür zu. */
	bool CreateReport(const FString& Description);

	/** Ordner für einzelne Aufnahmen. */
	static FString GetInputFolder();

private:
	bool HandleTicker(float DeltaSec);
	void AttachRecorder();
	void HandleCheatManager(UCheatManager* CheatManager);
	void OpenMenu();
	void CloseMenu();

	/** Aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLDebugTeleports> TeleportsAsset;

	UPROPERTY(Transient)
	TObjectPtr<const USLDebugTeleports> Teleports;

	UPROPERTY(Transient)
	TObjectPtr<USLInputRecorder> Recorder;

	FSLDebugTeleporter Teleporter;
	FSLBugReport Report;
	TWeakObjectPtr<ASLPlayerController> RecordedPlayer;
	bool bMeasuring = false;

	TSharedPtr<FSLDebugInputProcessor> InputProcessor;
	TSharedPtr<SSLDebugMenu> Menu;
	FSLBudgetCsv BudgetCsv;
	TSharedPtr<FSLBudgetOverlay> Overlay;
	TSharedPtr<SSLBudgetPanel> Panel;
	FTSTicker::FDelegateHandle Ticker;
	FDelegateHandle CheatHandle;
};
