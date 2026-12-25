// Weiterleitungen für umbenannte IDs. Asset: /Game/SL/Core/006_Datenmodell/DA_IdRedirects

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLIdRedirects.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLIdRedirects : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Alte ID zu neuer ID. Mehrere Umbenennungen hintereinander sind erlaubt, höchstens 5. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Definition")
	TMap<FName, FName> Redirects;

#if WITH_EDITOR
	/** Prüft Format, Kreise und zu lange Ketten. */
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
};
