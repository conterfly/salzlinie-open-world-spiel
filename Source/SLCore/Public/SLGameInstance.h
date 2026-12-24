// Spielinstanz: lebt vom Start bis zum Beenden und trägt USLServices und USLEventBus.

#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"

#include "SLGameInstance.generated.h"

UCLASS()
class SLCORE_API USLGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	/** Startet alle Subsysteme und protokolliert die Dauer. */
	virtual void Init() override;
};
