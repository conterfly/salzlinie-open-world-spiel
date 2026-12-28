// Anbieter von ISLStreaming für Tests: Der Bereich ist erst geladen, wenn der Test es sagt.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLStreaming.h"
#include "UObject/Object.h"

#include "SLTestStreaming.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestStreaming final : public UObject, public ISLStreaming
{
	GENERATED_BODY()

public:
	virtual void RequestPreload(FVector Location, float RadiusCm) override { ++RequestCount; }
	virtual bool IsReady(FVector Location) const override { return bReady; }

	int32 RequestCount = 0;
	bool bReady = false;
};
