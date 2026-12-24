// Schnittstelle ISLDialogue. Implementiert von Modul 086.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLDialogue.generated.h"

class AActor;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLDialogue : public UInterface
{
	GENERATED_BODY()
};

/** Einzelne Sätze und Gespräche. */
class SLCORE_API ISLDialogue
{
	GENERATED_BODY()

public:
	/** Spielt einen Satz beim Sprecher ab. */
	virtual void PlayLine(FName LineId, AActor* Speaker) = 0;

	/** Startet ein Gespräch. */
	virtual void StartConversation(FName ConversationId) = 0;
};
