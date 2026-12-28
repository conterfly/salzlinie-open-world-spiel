// Spielersteuerung: lädt die Eingabe-Konfiguration, führt den Kontextstapel und den Eingabepuffer
// und erkennt den Wechsel zwischen Tastatur und Gamepad.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "GameFramework/PlayerController.h"
#include "GameplayTagContainer.h"
#include "Input/SLInputBuffer.h"
#include "Input/SLInputConfig.h"
#include "Input/SLInputTypes.h"
#include "UObject/SoftObjectPtr.h"

#include "SLPlayerController.generated.h"

class APlayerCameraManager;
class UEnhancedInputLocalPlayerSubsystem;
class USLInputContextStack;
class USLInputRecorder;
class USLKeybindSettings;
struct FInputActionInstance;
struct FInputKeyEventArgs;

DECLARE_MULTICAST_DELEGATE_OneParam(FSLInputDeviceChanged, ESLInputDevice /*NewDevice*/);
DECLARE_MULTICAST_DELEGATE(FSLInputInterrupted);

UCLASS(Config = Game)
class SLCORE_API ASLPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

	/** Jede Taste und Achse geht zuerst an den Rekorder (Modul 007), falls einer läuft. */
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

	/** Nimmt die Klasse aus CameraManagerClass, wenn kein Blueprint eine andere vorgibt. */
	virtual void SpawnPlayerCameraManager() override;

	/** Die Engine ruft das auch auf, wenn das Fenster den Fokus verliert. */
	virtual void FlushPressedKeys() override;

	/** Legt einen Kontext auf den Stapel. false, wenn er schon dort liegt oder in der Konfiguration fehlt. */
	bool PushInputContext(ESLInputContext Context);

	/** false, wenn der Kontext nicht auf dem Stapel liegt. */
	bool PopInputContext(ESLInputContext Context);

	/**
	 * true, wenn die Aktion gerade eben oder kurz zu früh gedrückt wurde. Jeder Druck zählt nur einmal.
	 * Beispiel Springen: beim Drücken und beim Landen fragen, dann geht kein Sprung verloren.
	 */
	bool ConsumeBufferedInput(const FGameplayTag& Tag);

	/** nullptr, solange kein lokaler Spieler angemeldet ist. */
	const USLInputConfig* GetInputConfig() const { return InputConfig; }
	const USLInputContextStack* GetContextStack() const { return ContextStack; }

	/** nullptr, wenn die Benutzereinstellungen von Enhanced Input ausgeschaltet sind. */
	USLKeybindSettings* GetKeybindSettings() const;

	ESLInputDevice GetInputDevice() const { return InputDevice; }

	/** Echte Sekunden seit Start der Welt, unabhängig von Zeitlupe und Pause. */
	double GetInputTime() const;

	/** Zeichnet Eingaben auf oder spielt sie ab. nullptr schaltet es ab. Im Shipping-Build ohne Wirkung. */
	void SetInputRecorder(USLInputRecorder* NewRecorder);

	/** Zeitpunkt der letzten Unterbrechung auf derselben Uhr. */
	double GetLastInterruptTime() const { return LastInterruptTime; }

	/** Anderes Gerät benutzt, die Anzeige tauscht jetzt ihre Symbole. */
	FSLInputDeviceChanged OnInputDeviceChanged;

	/** Fokus verloren oder Grundkontext gewechselt: Laufende Aktionen wie Sprinten jetzt beenden. */
	FSLInputInterrupted OnInputInterrupted;

private:
	const USLInputConfig* LoadInputConfig();
	void BindBufferedActions();
	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem() const;

	void HandleBufferedAction(const FInputActionInstance& Instance);
	void HandleContextsChanged(bool bBaseChanged);
	void InterruptInput();

	/** Fragt das zuletzt benutzte Gerät ab und meldet einen Wechsel. */
	void UpdateInputDevice();

	UFUNCTION()
	void HandleHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId);

	/** Aus DefaultGame.ini. Fehlt das Asset, gilt die Standardbelegung aus dem Code. */
	UPROPERTY(Config)
	TSoftObjectPtr<USLInputConfig> InputConfigAsset;

	/** Aus DefaultGame.ini, denn SLCore kennt SLRender nicht. */
	UPROPERTY(Config)
	TSoftClassPtr<APlayerCameraManager> CameraManagerClass;

	UPROPERTY(Transient)
	TObjectPtr<const USLInputConfig> InputConfig = nullptr;

	/** Kontexte aus der Konfiguration, auf das Tastaturlayout umgerechnet. */
	UPROPERTY(Transient)
	TArray<FSLInputContextEntry> Contexts;

	UPROPERTY(Transient)
	TObjectPtr<USLInputContextStack> ContextStack = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USLInputRecorder> InputRecorder = nullptr;

	FSLInputBuffer InputBuffer;
	ESLInputDevice InputDevice = ESLInputDevice::KeyboardMouse;

	/** Vor jeder möglichen Eingabe, damit am Anfang nichts als unterbrochen gilt. */
	double LastInterruptTime = -1.0;
};
