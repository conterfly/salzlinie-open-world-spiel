// Ein Gegenstand für Inventar und Läden, z. B. DA_Item_Example

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"

#include "SLItemDef.generated.h"

/** Grunddaten eines Gegenstands. Modul 076 ergänzt Gewicht, Volumen, Stapel, Gruppe und Preis. */
UCLASS(BlueprintType, meta = (SLIdDomain = "Item"))
class SLCORE_API USLItemDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Ein bis zwei Sätze für das Inventar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Item", meta = (SLRequired, MultiLine = "true"))
	FText Description;
};
