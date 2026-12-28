// Orte für sl.Teleport.To. Asset: /Game/SL/Core/007_Debug-Werkzeuge/DA_DebugTeleports

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugPlace.h"
#include "Engine/DataAsset.h"

#include "SLDebugTeleports.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLDebugTeleports : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Orte, die zu dieser Karte gehören. */
	TArray<FSLDebugPlace> GetPlaces(FName Map) const;

	/** nullptr, wenn es den Ort auf der Karte nicht gibt. Groß- und Kleinschreibung ist egal. */
	const FSLDebugPlace* FindPlace(FName Name, FName Map) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Debug", meta = (SLRequired, TitleProperty = "Name"))
	TArray<FSLDebugPlace> Places;
};
