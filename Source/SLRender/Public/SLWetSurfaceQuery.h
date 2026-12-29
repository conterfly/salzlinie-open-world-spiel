// Hülle um die Untergrund-Abfrage aus Modul 009: ergänzt Nässe, Wassertiefe und die Haftung dazu.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "UObject/Object.h"

#include "SLWetSurfaceQuery.generated.h"

class USLWetnessSubsystem;

/** Gehört USLWetnessSubsystem und meldet sich dort als Hülle an. Nur im Game Thread benutzen. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class SLRENDER_API USLWetSurfaceQuery final : public UObject, public ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	virtual FSLSurfaceState QuerySurface(FVector Location) const override;

	/** Rechnet nur die Nässe in einen bekannten Untergrund hinein. */
	void AddWater(const FVector& Location, FSLSurfaceState& InOutState) const;

private:
	const USLWetnessSubsystem* GetWetness() const;
};
