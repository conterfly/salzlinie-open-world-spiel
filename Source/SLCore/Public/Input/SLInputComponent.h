// Eingabekomponente, die Aktionen über Gameplay Tags bindet statt über Asset-Verweise.
// Eingetragen in Config/DefaultInput.ini, deshalb bekommt auch jede Spielfigur diese Klasse.

#pragma once

#include "CoreMinimal.h"
#include "EnhancedInputComponent.h"
#include "GameplayTagContainer.h"

#include "SLInputComponent.generated.h"

class UInputAction;
class USLInputConfig;

UCLASS()
class SLCORE_API USLInputComponent : public UEnhancedInputComponent
{
	GENERATED_BODY()

public:
	/** Nur nötig, wenn der Besitzer weder ASLPlayerController ist noch von einem gesteuert wird. */
	void SetInputConfig(const USLInputConfig* NewConfig) { InputConfig = NewConfig; }

	/**
	 * Bindet eine Funktion an eine Aktion, z. B.
	 *   Input->BindByTag(SLInputTags::Jump, ETriggerEvent::Started, this, &AMyPawn::OnJump);
	 *
	 * Started: Aktion ausgelöst, genau einmal, auch bei Tippen und Halten.
	 * Triggered: jeden Frame, solange sie anhält, für Achsen wie Bewegen.
	 * Completed: Aktion beendet.
	 *
	 * Erlaubte Signaturen: void(), void(const FInputActionValue&), void(const FInputActionInstance&).
	 * nullptr, wenn es den Tag nicht gibt.
	 */
	template <typename UserClass, typename FuncType>
	FEnhancedInputActionEventBinding* BindByTag(const FGameplayTag& Tag, ETriggerEvent TriggerEvent, UserClass* Object, FuncType Func)
	{
		const UInputAction* const Action = FindAction(Tag);
		return Action != nullptr ? &BindAction(Action, TriggerEvent, Object, Func) : nullptr;
	}

private:
	const UInputAction* FindAction(const FGameplayTag& Tag) const;

	UPROPERTY(Transient)
	TObjectPtr<const USLInputConfig> InputConfig = nullptr;
};
