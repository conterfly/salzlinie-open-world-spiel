// Ersatz für ISLGroundTracks, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLGroundTracks.h"
#include "UObject/Object.h"

#include "SLNullGroundTracks.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullGroundTracks final : public UObject, public ISLGroundTracks
{
	GENERATED_BODY()

public:
	virtual void AddTire(const FSLTireTrack& Track, const FSLSurfaceState& Ground) override {}
	virtual void AddFootprint(const FSLFootprint& Print, const FSLSurfaceState& Ground) override {}
};
