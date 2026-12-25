// Ein Laden, z. B. DA_Shop_Example

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"

#include "SLShopDef.generated.h"

/** Grunddaten eines Ladens. Modul 079 ergänzt Warenliste, Zeiten und Personal. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Shop"))
class SLCORE_API USLShopDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** ID der Region, in der der Laden steht. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Shop", meta = (SLRequired, SLDefinitionId = "Region"))
	FName RegionId;
};
