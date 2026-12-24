// Schnittstelle ISLCameraDirector. Implementiert von Modul 029.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "UObject/Interface.h"

#include "SLCameraDirector.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLCameraDirector : public UInterface
{
	GENERATED_BODY()
};

/** Stapel der Kameramodi. */
class SLCORE_API ISLCameraDirector
{
	GENERATED_BODY()

public:
	/** Legt einen Kameramodus oben auf den Stapel. */
	virtual void PushMode(FGameplayTag Mode, float BlendSec) = 0;

	/** Entfernt den Kameramodus vom Stapel. */
	virtual void PopMode(FGameplayTag Mode) = 0;
};
