// Zählender Empfänger für Tests des Ereignisbusses.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SLEventPayloads.h"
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
	}

	int32 CallCount = 0;
	int32 LastHour = INDEX_NONE;
};
