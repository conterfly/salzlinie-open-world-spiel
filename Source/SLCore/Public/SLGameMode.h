// Spielmodus für alle Karten mit der Steuerung aus Modul 003 und der Figur aus Modul 031. Das HUD kommt mit Modul 097.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "UObject/SoftObjectPtr.h"

#include "SLGameMode.generated.h"

UCLASS()
class SLCORE_API ASLGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ASLGameMode();

	/** Nimmt die Figur aus PawnClass, wenn kein Blueprint eine andere vorgibt. */
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;

	/** BP_Character_Mara oder, solange der Blueprint fehlt, die Figur aus dem Code. nullptr, wenn beide fehlen. */
	static UClass* LoadPawnClass();

private:
	/** Aus DefaultGame.ini, denn SLCore kennt SLCharacter nicht. */
	UPROPERTY(Config)
	TSoftClassPtr<APawn> PawnClass;

	/** Ersatz ohne Assets, ebenfalls aus DefaultGame.ini. */
	UPROPERTY(Config)
	TSoftClassPtr<APawn> FallbackPawnClass;
};
