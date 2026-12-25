// Spielmodus für alle Karten mit der Steuerung aus Modul 003. Figur und HUD kommen mit den Modulen 031 und 097.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "SLGameMode.generated.h"

UCLASS()
class SLCORE_API ASLGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASLGameMode();
};
