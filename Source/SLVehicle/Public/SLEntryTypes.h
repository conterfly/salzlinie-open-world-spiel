// Aufzählungen für das Ein- und Aussteigen (Modul 050).

#pragma once

#include "CoreMinimal.h"

#include "SLEntryTypes.generated.h"

/** Abschnitt beim Ein- und Aussteigen. Neue Abschnitte hinten anhängen. */
UENUM(BlueprintType)
enum class ESLEntryPhase : uint8
{
	/** Läuft zur Tür. */
	Approach,

	OpenDoor,
	Sit,
	CloseDoor,

	/** Sitzt am Steuer, der Spieler steuert das Auto. */
	Seated,

	Exit,

	/** Zu Fuß, kein Ablauf aktiv. */
	None,

	/** Rutscht auf den anderen Vordersitz, weil die Fahrertür zu wenig Platz hat. */
	Slide
};

/** Art auszusteigen. */
UENUM(BlueprintType)
enum class ESLExitKind : uint8
{
	Door,

	/** Durchs Fenster, wenn das Auto liegt oder neben den Türen kein Boden ist. */
	Climb,

	/** Sprung aus dem fahrenden Auto mit Sturz. */
	Jump
};
