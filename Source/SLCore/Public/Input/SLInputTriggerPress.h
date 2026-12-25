// Auslöser für Tippen und Halten mit der Haltezeit aus den Spielereinstellungen.

#pragma once

#include "CoreMinimal.h"
#include "Input/SLInputTypes.h"
#include "Input/SLPressTimer.h"
#include "InputTriggers.h"

#include "SLInputTriggerPress.generated.h"

/**
 * Meldet anders als die Auslöser der Engine keinen Zwischenzustand. Dadurch bedeutet
 * ETriggerEvent::Started bei jeder Taste dasselbe: Jetzt ist die Aktion ausgelöst.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "SL Tap or Hold"))
class SLCORE_API USLInputTriggerPress : public UInputTrigger
{
	GENERATED_BODY()

public:
	USLInputTriggerPress();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Trigger Settings")
	ESLPressType PressType = ESLPressType::Tap;

protected:
	virtual ETriggerState UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue ModifiedValue, float DeltaTime) override;

private:
	FSLPressTimer Timer;

	/** Ersatzuhr ohne Spieler. */
	double LocalTime = 0.0;
};
