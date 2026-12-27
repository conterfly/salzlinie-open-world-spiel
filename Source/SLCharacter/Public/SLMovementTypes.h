// Gangarten und eigene Bewegungsmodi der Spielfigur.

#pragma once

#include "CoreMinimal.h"

#include "SLMovementTypes.generated.h"

/** Gangart am Boden. Das Tempo je Gangart steht in USLMovementSettings. */
UENUM(BlueprintType)
enum class ESLGait : uint8
{
	Walk,
	Jog,
	Sprint
};

/** Wert von CustomMovementMode, solange die Engine MOVE_Custom meldet. Neue Modi hinten anhängen. */
UENUM(BlueprintType)
enum class ESLMovementMode : uint8
{
	None,

	/** Klettern, Bewegung kommt mit Modul 032. */
	Climb,

	/** Leiter, Bewegung kommt mit Modul 032. */
	Ladder,

	/** Schwimmen an der Oberfläche, Bewegung kommt mit Modul 033. */
	SwimSurface,

	/** Tauchen, Bewegung kommt mit Modul 033. */
	Dive
};
