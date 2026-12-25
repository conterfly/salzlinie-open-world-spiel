// Eine Region des Staates Veyara, z. B. DA_Region_PortHalden

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"

#include "SLRegionDef.generated.h"

/** Grunddaten einer Region. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Region"))
class SLCORE_API USLRegionDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Ein bis zwei Sätze für Karte und Reisemenü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Region", meta = (SLRequired, MultiLine = "true"))
	FText Description;

	/** Fläche. Alle Regionen zusammen ergeben 150 km². */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Region", meta = (ClampMin = "0.1", ClampMax = "150"))
	float AreaKm2 = 0.0f;
};
