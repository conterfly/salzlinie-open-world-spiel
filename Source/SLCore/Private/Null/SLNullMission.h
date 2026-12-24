// Ersatz für ISLMission, solange kein Anbieter angemeldet ist.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/SLMission.h"
#include "UObject/Object.h"

#include "SLNullMission.generated.h"

/** Zustandslos. USLServices benutzt nur das Klassen-Standardobjekt. */
UCLASS(Transient, NotBlueprintable, NotBlueprintType)
class USLNullMission final : public UObject, public ISLMission
{
	GENERATED_BODY()

public:
	virtual void StartMission(FName MissionId) override {}

	virtual ESLMissionState GetState(FName MissionId) const override { return ESLMissionState::Locked; }
};
