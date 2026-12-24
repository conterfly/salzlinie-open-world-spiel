// Ersatz für ISLInteractable, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLInteractable.h"
#include "UObject/Object.h"

#include "SLNullInteractable.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullInteractable final : public UObject, public ISLInteractable
{
	GENERATED_BODY()

public:
	virtual bool CanInteract(AActor* Actor) const override { return false; }

	virtual void BeginInteract(AActor* Actor) override {}

	virtual FText GetPrompt() const override { return FText::GetEmpty(); }
};
