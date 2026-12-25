#include "Input/SLInputLookup.h"

#include "EnhancedPlayerInput.h"
#include "Input/SLInputTuning.h"
#include "Input/SLKeybindSettings.h"
#include "SLPlayerController.h"

const ASLPlayerController* SLInputLookup::FindController(const UEnhancedPlayerInput* PlayerInput)
{
	return PlayerInput != nullptr ? Cast<ASLPlayerController>(PlayerInput->GetOuter()) : nullptr;
}

const FSLInputTuning& SLInputLookup::GetTuning(const UEnhancedPlayerInput* PlayerInput)
{
	const ASLPlayerController* const Controller = FindController(PlayerInput);
	const USLKeybindSettings* const Settings = Controller != nullptr ? Controller->GetKeybindSettings() : nullptr;
	return Settings != nullptr ? Settings->GetTuning() : GetDefault<USLKeybindSettings>()->GetTuning();
}
