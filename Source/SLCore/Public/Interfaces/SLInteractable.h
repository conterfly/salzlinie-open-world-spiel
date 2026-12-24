// Schnittstelle ISLInteractable. Implementiert von Modul 014, 050, 079.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLInteractable.generated.h"

class AActor;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Objekt, das eine Figur benutzen kann. */
class SLCORE_API ISLInteractable
{
	GENERATED_BODY()

public:
	/** Darf die Figur das Objekt gerade benutzen? */
	virtual bool CanInteract(AActor* Actor) const = 0;

	/** Startet die Benutzung. */
	virtual void BeginInteract(AActor* Actor) = 0;

	/** Hinweistext für das HUD. */
	virtual FText GetPrompt() const = 0;
};
