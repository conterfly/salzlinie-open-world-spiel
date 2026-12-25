// Eine Mission, z. B. DA_Mission_Example

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"

#include "SLMissionDef.generated.h"

/** Grunddaten einer Mission. Modul 085 ergänzt Schritte, Bedingungen und Lohn. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Mission"))
class SLCORE_API USLMissionDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Worum es geht, für das Missionsmenü. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mission", meta = (SLRequired, MultiLine = "true"))
	FText Summary;

	/** Akt 1 bis 5. 0 heißt: Nebenmission. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Mission", meta = (ClampMin = "0", ClampMax = "5"))
	int32 ActNumber = 0;
};
