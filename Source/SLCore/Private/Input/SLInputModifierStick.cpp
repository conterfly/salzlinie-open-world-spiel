#include "Input/SLInputModifierStick.h"

#include "EnhancedPlayerInput.h"
#include "Input/SLInputLookup.h"
#include "Input/SLInputMath.h"
#include "Input/SLInputTuning.h"

FInputActionValue USLInputModifierStick::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const FVector Raw = CurrentValue.Get<FVector>();
	const FVector2D Shaped = SLInputMath::ApplyStickResponse(FVector2D(Raw.X, Raw.Y), SLInputLookup::GetTuning(PlayerInput));
	return FInputActionValue(CurrentValue.GetValueType(), FVector(Shaped.X, Shaped.Y, Raw.Z));
}
