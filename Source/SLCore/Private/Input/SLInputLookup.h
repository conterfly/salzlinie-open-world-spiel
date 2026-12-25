// Findet zu einem UEnhancedPlayerInput die Spielereinstellungen und die Uhr. Nur für SLCore.

#pragma once

#include "CoreMinimal.h"

class UEnhancedPlayerInput;
class ASLPlayerController;
struct FSLInputTuning;

namespace SLInputLookup
{
	const ASLPlayerController* FindController(const UEnhancedPlayerInput* PlayerInput);

	/** Ohne Spieler, z. B. in der Asset-Vorschau, gelten die Standardwerte der Klasse. */
	const FSLInputTuning& GetTuning(const UEnhancedPlayerInput* PlayerInput);
}
