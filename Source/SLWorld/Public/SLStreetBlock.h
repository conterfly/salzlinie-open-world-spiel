// Boden eines Baublocks: Hof und Gehwege. In L_M1 auch die Straße rundherum, sonst kommt sie vom Straßennetz (011).

#pragma once

#include "CoreMinimal.h"
#include "SLPartActor.h"

#include "SLStreetBlock.generated.h"

/** Fahrbahn, Bordsteine, Gehwege und Hof mit Kollision. Pivot ist die Mitte des Blocks auf Höhe der Fahrbahn. */
UCLASS()
class SLWORLD_API ASLStreetBlock : public ASLPartActor
{
	GENERATED_BODY()

public:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Aus, wenn der Block zwischen Straßen des Netzes steht. Gilt ab dem nächsten Aufbau. */
	void SetWithRoad(bool bInWithRoad) { bWithRoad = bInWithRoad; }

	bool HasRoad() const { return bWithRoad; }

private:
	/** Fahrbahn und äußerer Gehweg rund um den Block. */
	UPROPERTY(EditAnywhere, Category = "SL|Building")
	bool bWithRoad = true;
};
