// Kategorie „SL“ im Gameplay Debugger (Taste Apostroph, Platz 5 auf dem Ziffernblock).
// Zeigt, was der angeschaute Actor über ISLDebugInfo meldet, sonst die eigene Figur oder ihr Auto.

#pragma once

#include "CoreMinimal.h"

#if WITH_SL_DEBUG && WITH_GAMEPLAY_DEBUGGER

#include "GameplayDebuggerCategory.h"

class FSLGameplayDebuggerCategory_SL final : public FGameplayDebuggerCategory
{
public:
	/** Platz auf dem Ziffernblock. */
	static constexpr int32 SlotIndex = 5;

	FSLGameplayDebuggerCategory_SL();

	/** Von FSLCoreModule beim Start und beim Ende. */
	static void Register();
	static void Unregister();

	virtual void CollectData(APlayerController* OwnerPC, AActor* DebugActor) override;
};

#endif
