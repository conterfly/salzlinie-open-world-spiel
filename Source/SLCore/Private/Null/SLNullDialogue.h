// Ersatz für ISLDialogue, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLDialogue.h"
#include "UObject/Object.h"

#include "SLNullDialogue.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullDialogue final : public UObject, public ISLDialogue
{
	GENERATED_BODY()

public:
	virtual void PlayLine(FName LineId, AActor* Speaker) override {}

	virtual void StartConversation(FName ConversationId) override {}
};
