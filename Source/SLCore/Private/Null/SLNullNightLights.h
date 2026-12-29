// Ersatz für ISLNightLights, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLNightLights.h"
#include "UObject/Object.h"

#include "SLNullNightLights.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullNightLights final : public UObject, public ISLNightLights
{
	GENERATED_BODY()

public:
	virtual bool IsDark() const override { return false; }
	virtual double GetDaylightLx(const FVector& Place, const AActor* Ignored) const override { return 100000.0; }
	virtual FName GetPowerGroup(const FVector& Place) const override { return NAME_None; }
	virtual bool HasPower(const FVector& Place) const override { return true; }
	virtual bool SetPower(FName Group, bool bOn) override { return false; }
	virtual double GetLampLx(const FVector& Place, const FVector& Normal) const override { return 0.0; }
	virtual void AddHouse(AActor& House) override {}
	virtual void SetHeadlights(AActor& Vehicle, ESLHeadlights Mode) override {}
	virtual ESLHeadlights GetHeadlights(const AActor& Vehicle) const override { return ESLHeadlights::Off; }
};
