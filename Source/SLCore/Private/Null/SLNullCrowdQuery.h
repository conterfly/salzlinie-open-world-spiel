// Ersatz für ISLCrowdQuery, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLCrowdQuery.h"
#include "UObject/Object.h"

#include "SLNullCrowdQuery.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullCrowdQuery final : public UObject, public ISLCrowdQuery
{
	GENERATED_BODY()

public:
	virtual TArray<FGuid> GetNpcsInRadius(FVector Location, float RadiusCm) const override { return TArray<FGuid>(); }

	virtual AActor* PromoteToActor(FGuid Npc) override { return nullptr; }
};
