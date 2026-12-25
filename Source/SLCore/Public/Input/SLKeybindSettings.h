// Spielereinstellungen der Eingabe: Tastenbelegung mit Konfliktprüfung, Totzone, Kurve und Haltezeit.
// Eingetragen in Config/DefaultInput.ini als UserSettingsClass, gespeichert von Enhanced Input.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Input/SLInputConfig.h"
#include "Input/SLInputTuning.h"
#include "Input/SLKeyBinding.h"
#include "UserSettings/EnhancedInputUserSettings.h"

#include "SLKeybindSettings.generated.h"

/** Taste abgelehnt, weil schon belegt. Kommt im selben Aufruf wie der Versuch. */
DECLARE_MULTICAST_DELEGATE_TwoParams(FSLKeyConflictFound, FName /*MappingName*/, const TArray<FName>& /*ConflictingNames*/);

UCLASS()
class SLCORE_API USLKeybindSettings : public UEnhancedInputUserSettings
{
	GENERATED_BODY()

public:
	/** Meldet alle Kontexte an. Erst danach lassen sich ihre Tasten umbelegen. */
	void RegisterContexts(const USLInputConfig& Config, TConstArrayView<FSLInputContextEntry> Contexts);

	/** Legt eine Taste fest. Bei jedem anderen Ergebnis als Success bleibt die alte Belegung. */
	ESLRebindResult Rebind(FName MappingName, const FKey& NewKey);

	/** Stellt die Standardtaste wieder her, sofern sie frei ist. */
	ESLRebindResult ResetBinding(FName MappingName);

	/** Stellt alle Standardtasten wieder her. */
	void ResetAllBindings();

	/** Schreibt Belegung und Werte auf die Platte. Das Menü ruft das beim Übernehmen auf. */
	void SaveChanges();

	/** Andere Zuweisungen, die diese Taste gleichzeitig nutzen würden. */
	TArray<FName> FindConflicts(FName MappingName, const FKey& Key) const;

	/** Ungültige Taste, wenn es die Zuweisung nicht gibt. */
	FKey GetCurrentKey(FName MappingName) const;

	/** Aktuelle Tasten einer Aktion, z. B. für die Anzeige „E: Einsteigen“. */
	TArray<FKey> GetKeysForAction(const FGameplayTag& Action, ESLInputContext Context, ESLInputDevice Device) const;

	/** Alle umbelegbaren Zuweisungen für das Menü. */
	TConstArrayView<FSLKeyBinding> GetBindings() const { return Bindings; }

	const FSLInputTuning& GetTuning() const { return bHasCustomTuning ? CustomTuning : DefaultTuning; }
	void SetTuning(const FSLInputTuning& NewTuning);
	void SetDefaultTuning(const FSLInputTuning& NewTuning);
	void ResetTuning();

	/** Prüft auch dann, wenn jemand die Funktion der Engine direkt aufruft. */
	virtual void MapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason) override;

	FSLKeyConflictFound OnKeyConflict;

private:
	const FSLKeyBinding* FindBinding(FName MappingName) const;

	/** Übernimmt geänderte Tasten im nächsten Frame ins laufende Spiel. */
	void RefreshMappings() const;

	UPROPERTY(SaveGame)
	FSLInputTuning CustomTuning;

	UPROPERTY(SaveGame)
	bool bHasCustomTuning = false;

	/** Aus USLInputConfig, wird nicht gespeichert. */
	UPROPERTY(Transient)
	FSLInputTuning DefaultTuning;

	/** Bei jedem Start neu aus den Kontexten gelesen. */
	TArray<FSLKeyBinding> Bindings;
};
