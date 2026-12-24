// Ersatz für ISLCameraDirector, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLCameraDirector.h"
#include "UObject/Object.h"

#include "SLNullCameraDirector.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullCameraDirector final : public UObject, public ISLCameraDirector
{
	GENERATED_BODY()

public:
	virtual void PushMode(FGameplayTag Mode, float BlendSec) override {}

	virtual void PopMode(FGameplayTag Mode) override {}
};
