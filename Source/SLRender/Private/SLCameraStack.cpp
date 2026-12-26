#include "SLCameraStack.h"

void FSLCameraStack::Push(const FGameplayTag& Mode, double BlendSec)
{
	Entries.RemoveAll([&Mode](const FEntry& Entry) { return Entry.Mode == Mode; });
	Entries.Add({ Mode, BlendSec });
	LastBlendSec = BlendSec;
}

bool FSLCameraStack::Pop(const FGameplayTag& Mode)
{
	const int32 Index = Entries.IndexOfByPredicate([&Mode](const FEntry& Entry) { return Entry.Mode == Mode; });
	if (Index == INDEX_NONE)
	{
		return false;
	}
	if (Index == Entries.Num() - 1)
	{
		// Liegt der Modus verdeckt, ändert sich das Bild nicht, und die Zeit des laufenden Wechsels bleibt gültig.
		LastBlendSec = Entries[Index].BlendSec;
	}
	Entries.RemoveAt(Index);
	return true;
}
