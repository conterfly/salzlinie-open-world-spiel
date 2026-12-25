// Merkt sich zu früh gedrückte Aktionen, z. B. Springen kurz vor der Landung.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/** Zeiten in echten Sekunden. */
class SLCORE_API FSLInputBuffer
{
public:
	void Press(const FGameplayTag& Tag, double Now);

	/** true, wenn der Druck höchstens Window Sekunden her ist. Jeder Druck zählt nur einmal. */
	bool Consume(const FGameplayTag& Tag, double Now, float Window);

	void Clear();

private:
	TMap<FGameplayTag, double> PressedAt;
};
