// Eine spielbare Figur, z. B. DA_Char_Mara

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"

#include "SLCharacterDef.generated.h"

/** Steckbrief einer spielbaren Figur. Die Wirkung ihrer Fähigkeit folgt in Modul 039. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Char"))
class SLCORE_API USLCharacterDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Beruf oder Vorgeschichte in einem Wort. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Character", meta = (SLRequired))
	FText Occupation;

	/** Dauer der Fähigkeit. 0 heißt: wirkt dauerhaft. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Character", meta = (ClampMin = "0", ClampMax = "60"))
	float AbilityDurationSec = 0.0f;

	/** Abklingzeit der Fähigkeit. 0 heißt: keine. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Character", meta = (ClampMin = "0", ClampMax = "600"))
	float AbilityCooldownSec = 0.0f;
};
