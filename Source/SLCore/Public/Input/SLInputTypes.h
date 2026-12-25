// Gemeinsame Aufzählungen der Eingabe.

#pragma once

#include "CoreMinimal.h"

#include "SLInputTypes.generated.h"

/** Eingabekontexte. Vorrang und Verdecken stehen im Data Asset USLInputConfig. */
UENUM(BlueprintType)
enum class ESLInputContext : uint8
{
	OnFoot,
	Vehicle,
	Air,
	Water,
	Aim,
	UI
};

/** Wann eine Taste ihre Aktion auslöst. Tippen und Halten dürfen sich eine Taste teilen. */
UENUM(BlueprintType)
enum class ESLPressType : uint8
{
	/** Sofort beim Drücken. */
	Down,

	/** Beim Loslassen vor der Haltezeit. */
	Tap,

	/** Ab der Haltezeit bis zum Loslassen. */
	Hold
};

UENUM(BlueprintType)
enum class ESLInputDevice : uint8
{
	KeyboardMouse,
	Gamepad
};

/** Ergebnis einer Umbelegung. */
UENUM(BlueprintType)
enum class ESLRebindResult : uint8
{
	Success,

	/** Taste ist schon belegt, die alte Belegung bleibt. */
	Conflict,

	/** Taste passt nicht, z. B. Gamepad-Taste auf einen Tastaturplatz. */
	WrongKey,

	/** Diese Zuweisung gibt es nicht. */
	UnknownMapping,

	/** Die Engine hat die Änderung abgelehnt, Grund steht im Log. */
	Failed
};
