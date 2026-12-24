// Ersatz für ISLWorldClock, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWorldClock.h"
#include "UObject/Object.h"

#include "SLNullWorldClock.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullWorldClock final : public UObject, public ISLWorldClock
{
	GENERATED_BODY()

public:
	// Mittag, damit die Welt ohne Uhr hell bleibt.
	virtual float GetGameHour() const override { return 12.0f; }

	virtual int32 GetGameDay() const override { return 0; }

	virtual void SetTimeScale(float TimeScale) override {}
};
