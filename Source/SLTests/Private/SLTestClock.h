// Fester Anbieter von ISLWorldClock für Tests des Dienst-Verzeichnisses.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLWorldClock.h"
#include "UObject/Object.h"

#include "SLTestClock.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestClock final : public UObject, public ISLWorldClock
{
	GENERATED_BODY()

public:
	virtual float GetGameHour() const override { return 3.5f; }
	virtual int32 GetGameDay() const override { return 7; }
	virtual void SetTimeScale(float TimeScale) override { LastTimeScale = TimeScale; }

	float LastTimeScale = -1.0f;
};
