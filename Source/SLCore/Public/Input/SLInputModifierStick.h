// Totzone und Antwortkurve der Sticks aus den Spielereinstellungen.

#pragma once

#include "CoreMinimal.h"
#include "InputModifiers.h"

#include "SLInputModifierStick.generated.h"

UCLASS(NotBlueprintable, meta = (DisplayName = "SL Stick Response"))
class SLCORE_API USLInputModifierStick : public UInputModifier
{
	GENERATED_BODY()

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
