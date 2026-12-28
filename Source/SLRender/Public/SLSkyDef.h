// Ein Himmelsbild als Asset, z. B. DA_Sky_Overcast. Zahlen aus SourceData/022_Himmel-und-Wolken/SLSkyDef.csv

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLSkyState.h"

#include "SLSkyDef.generated.h"

/** Je Wetter aus Master 1.4 gibt es genau ein Bild mit demselben Namen. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Sky"))
class SLRENDER_API USLSkyDef : public USLDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Sky")
	FSLSkyState State;
};
