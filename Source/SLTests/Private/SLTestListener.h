// Zählender Empfänger für Tests des Ereignisbusses.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SLEventPayloads.h"
#include "SLTypes.h"
#include "StructUtils/InstancedStruct.h"
#include "UObject/Object.h"

#include "SLTestListener.generated.h"

UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLTestListener final : public UObject
{
	GENERATED_BODY()

public:
	void OnEvent(FGameplayTag Tag, const FInstancedStruct& Payload)
	{
		++CallCount;
		if (const FSLHourPayload* const Hour = Payload.GetPtr<FSLHourPayload>())
		{
			LastHour = Hour->Hour;
		}
		if (const FSLHitInfo* const Hit = Payload.GetPtr<FSLHitInfo>())
		{
			Hits.Add(*Hit);
		}
		if (const FSLCrimeEvent* const Crime = Payload.GetPtr<FSLCrimeEvent>())
		{
			Crimes.Add(*Crime);
		}
	}

	int32 CallCount = 0;
	int32 LastHour = INDEX_NONE;

	/** Alle gemeldeten Treffer der Reihe nach. */
	UPROPERTY(Transient)
	TArray<FSLHitInfo> Hits;

	/** Ebenso alle Taten. */
	UPROPERTY(Transient)
	TArray<FSLCrimeEvent> Crimes;
};
