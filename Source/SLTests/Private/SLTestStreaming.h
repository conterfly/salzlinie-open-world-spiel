// Anbieter von ISLStreaming für Tests: Der Bereich ist erst geladen, wenn der Test es sagt.

#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Interfaces/SLStreaming.h"
#include "SLServices.h"
#include "SLStreamingSubsystem.h"
#include "UObject/Object.h"

#include "SLTestStreaming.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestStreaming final : public UObject, public ISLStreaming
{
	GENERATED_BODY()

public:
	/** Tritt in dieser Welt an die Stelle des echten Anbieters. */
	void TakeOver(const UWorld& World)
	{
		USLServices* const Services = USLServices::Get(&World);
		Services->Unregister<ISLStreaming>(World.GetSubsystem<USLStreamingSubsystem>());
		Services->Register<ISLStreaming>(this);
	}

	virtual void RequestPreload(FVector Location, float RadiusCm) override { ++RequestCount; }
	virtual bool IsReady(FVector Location) const override { return bReady; }

	int32 RequestCount = 0;
	bool bReady = false;
};
