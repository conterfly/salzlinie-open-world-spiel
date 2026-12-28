// Wann ein eingereihtes Ereignis ankommt.

#pragma once

#include "CoreMinimal.h"

#include "SLEventPriority.generated.h"

/** Gilt nur für USLEventBus::BroadcastQueued. Broadcast stellt immer sofort zu. */
UENUM(BlueprintType)
enum class ESLEventPriority : uint8
{
	/** Noch im selben Bild, auch über das Zeitbudget hinaus. */
	Immediate,

	/** Spätestens im nächsten Bild, solange das Zeitbudget reicht. */
	Normal,

	/** Wenn Zeit übrig ist, spätestens nach 10 Bildern. */
	Low,

	Count UMETA(Hidden)
};
