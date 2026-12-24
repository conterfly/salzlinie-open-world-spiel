// Ersatz für ISLRoadGraph, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLRoadGraph.h"
#include "UObject/Object.h"

#include "SLNullRoadGraph.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullRoadGraph final : public UObject, public ISLRoadGraph
{
	GENERATED_BODY()

public:
	virtual FSLLaneInfo GetNearestLane(FVector Location) const override { return FSLLaneInfo(); }

	virtual TArray<FVector> FindRoute(FVector From, FVector To) const override { return TArray<FVector>(); }
};
