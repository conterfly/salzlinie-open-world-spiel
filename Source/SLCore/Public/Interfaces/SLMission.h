// Schnittstelle ISLMission. Implementiert von Modul 085.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLMission.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLMission : public UInterface
{
	GENERATED_BODY()
};

/** Start und Zustand von Missionen. */
class SLCORE_API ISLMission
{
	GENERATED_BODY()

public:
	/** Startet eine Mission. */
	virtual void StartMission(FName MissionId) = 0;

	/** Zustand einer Mission. */
	virtual ESLMissionState GetState(FName MissionId) const = 0;
};
