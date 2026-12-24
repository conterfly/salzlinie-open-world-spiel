// Ersatz für ISLStreaming, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLStreaming.h"
#include "UObject/Object.h"

#include "SLNullStreaming.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullStreaming final : public UObject, public ISLStreaming
{
	GENERATED_BODY()

public:
	virtual void RequestPreload(FVector Location, float RadiusCm) override {}

	// Ohne Streaming ist die Karte vollständig geladen.
	virtual bool IsReady(FVector Location) const override { return true; }
};
