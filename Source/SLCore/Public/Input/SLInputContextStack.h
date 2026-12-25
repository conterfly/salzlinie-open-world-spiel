// Stapel der Eingabekontexte: Der oberste gewinnt, verdeckte Kontexte bekommen keine Eingaben.

#pragma once

#include "CoreMinimal.h"
#include "Delegates/Delegate.h"
#include "Input/SLInputConfig.h"
#include "UObject/Object.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "SLInputContextStack.generated.h"

class UEnhancedInputLocalPlayerSubsystem;

/** bBaseChanged = false, wenn nur ein ergänzender Kontext wie Zielen dazukam oder wegfiel. */
DECLARE_MULTICAST_DELEGATE_OneParam(FSLInputContextsChanged, bool /*bBaseChanged*/);

UCLASS(Transient)
class SLCORE_API USLInputContextStack : public UObject
{
	GENERATED_BODY()

public:
	/** Ab jetzt landen die aktiven Kontexte in Enhanced Input. nullptr löst die Verbindung. */
	void AttachTo(UEnhancedInputLocalPlayerSubsystem* NewSubsystem);

	/** false, wenn der Kontext schon auf dem Stapel liegt, sonst würde jede Aktion doppelt auslösen. */
	bool Push(const FSLInputContextEntry& Entry);

	/** Nimmt den Kontext heraus, egal wo er liegt. false, wenn er nicht auf dem Stapel ist. */
	bool Pop(ESLInputContext Context);

	bool Contains(ESLInputContext Context) const;

	/** true, wenn der Kontext auf dem Stapel liegt und nicht verdeckt ist. */
	bool IsActive(ESLInputContext Context) const;

	int32 Num() const { return Entries.Num(); }

	FSLInputContextsChanged OnChanged;

private:
	/** Alle Einträge ab diesem Index sind aktiv. */
	int32 GetFirstActiveIndex() const;

	/** Gleicht Enhanced Input an. Die Engine baut die Tasten noch vor dem nächsten Frame um. */
	void Apply();

	/** Von unten nach oben. */
	UPROPERTY(Transient)
	TArray<FSLInputContextEntry> Entries;

	/** Was gerade in Enhanced Input steht, der Index ist der Vorrang. */
	UPROPERTY(Transient)
	TArray<FSLInputContextEntry> Applied;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> Subsystem;
};
