// Eine Zeile in DA_EventPolicy.

#pragma once

#include "CoreMinimal.h"
#include "Events/SLEventPriority.h"
#include "GameplayTagContainer.h"

#include "SLEventRule.generated.h"

/** So behandelt der Bus eingereihte Ereignisse mit diesem Tag. */
USTRUCT(BlueprintType)
struct SLCORE_API FSLEventRule
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (Categories = "SL.Event", SLRequired))
	FGameplayTag Tag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event")
	ESLEventPriority Priority = ESLEventPriority::Normal;

	/** So lange sammelt der Bus gleiche Ereignisse und stellt danach nur das stärkste zu. 0 heißt: jedes einzeln. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (ClampMin = "0", ClampMax = "2", Units = "s"))
	float CoalesceSec = 0.0f;

	/** Feld im Payload mit einem Objekt. Nur Ereignisse mit demselben Objekt gelten als gleich. Leer heißt: alle mit diesem Tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (EditCondition = "CoalesceSec > 0"))
	FName KeyField;

	/** Zahlenfelder im Payload. Es bleibt das Ereignis mit dem höchsten Wert im ersten Feld, bei Gleichstand zählt das nächste. Leer heißt: das neueste. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Event", meta = (EditCondition = "CoalesceSec > 0"))
	TArray<FName> RankFields;
};
