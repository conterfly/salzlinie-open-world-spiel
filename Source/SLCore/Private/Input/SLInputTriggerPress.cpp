#include "Input/SLInputTriggerPress.h"

#include "EnhancedPlayerInput.h"
#include "Input/SLInputLookup.h"
#include "Input/SLInputTuning.h"
#include "SLPlayerController.h"

USLInputTriggerPress::USLInputTriggerPress()
{
	// Das Loslassen muss auch ohne Tastenwert ankommen.
	bShouldAlwaysTick = true;
}

ETriggerState USLInputTriggerPress::UpdateState_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue ModifiedValue, float DeltaTime)
{
	LocalTime += DeltaTime;
	double Now = LocalTime;
	if (const ASLPlayerController* const Controller = SLInputLookup::FindController(PlayerInput))
	{
		Now = Controller->GetInputTime();
		// Nach einem Fokusverlust meldet die Engine die Taste als losgelassen. Das ist kein Tippen.
		Timer.CancelPressBefore(Controller->GetLastInterruptTime());
	}
	return Timer.Update(IsActuated(ModifiedValue), Now, PressType, SLInputLookup::GetTuning(PlayerInput).HoldTimeSec) ? ETriggerState::Triggered : ETriggerState::None;
}
