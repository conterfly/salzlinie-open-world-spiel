// Kennung einer Anmeldung beim Ereignisbus.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"

/** Kommt von USLEventBus::Subscribe und wird für Unsubscribe gebraucht. */
struct FSLEventHandle
{
	bool IsValid() const { return Id != 0; }
	void Reset() { *this = FSLEventHandle(); }

private:
	friend class USLEventBus;

	FGameplayTag Tag;
	uint64 Id = 0;
};
