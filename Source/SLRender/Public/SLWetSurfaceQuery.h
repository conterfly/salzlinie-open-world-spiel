// Hülle um die Untergrund-Abfrage aus Modul 009: ergänzt, was Wetter und Sonne an dieser Stelle aus dem Boden machen.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLSurfaceQuery.h"
#include "UObject/Object.h"

#include "SLWetSurfaceQuery.generated.h"

class USLWetnessSubsystem;
struct FSLSoilRow;

/** Gehört USLWetnessSubsystem und meldet sich dort als Hülle an. Nur im Game Thread benutzen. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class SLRENDER_API USLWetSurfaceQuery final : public UObject, public ISLSurfaceQuery
{
	GENERATED_BODY()

public:
	virtual FSLSurfaceState QuerySurface(FVector Location) const override;

	/** Rechnet Nässe, Feuchte, Wärme und Tragkraft in einen bekannten Untergrund hinein. */
	void AddWeather(const FVector& Location, FSLSurfaceState& InOutState) const;

private:
	/** Weicher Boden: Tragkraft, Haftung und Staub nach dem Wasser darin. */
	static void AddSoil(const FSLSoilRow& Soil, FSLSurfaceState& InOutState);

	/** Stehendes Wasser. Ab HydroplaneDepthCm schwimmen Reifen auf. */
	static void AddPuddle(const USLWetnessSubsystem& Wetness, const FVector& Location, FSLSurfaceState& InOutState);

	const USLWetnessSubsystem* GetWetness() const;
};
