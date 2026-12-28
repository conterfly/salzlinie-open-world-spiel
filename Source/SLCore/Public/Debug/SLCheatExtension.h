// Kurze Befehle ohne Präfix für die Konsole, z. B. SLWeather Rain. Sie rufen die Befehle mit sl. auf.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CheatManager.h"

#include "SLCheatExtension.generated.h"

UCLASS()
class SLCORE_API USLCheatExtension final : public UCheatManagerExtension
{
	GENERATED_BODY()

public:
	/** Uhrzeit in Stunden, z. B. 21.5. */
	UFUNCTION(Exec)
	void SLTime(float Hour);

	/** Clear, Fair, Cloudy, Overcast, Fog, Rain, Thunderstorm oder Sandstorm. */
	UFUNCTION(Exec)
	void SLWeather(const FString& Weather);

	/** Name aus DA_DebugTeleports. */
	UFUNCTION(Exec)
	void SLTeleport(const FString& Place);

	/** Fahndungsstufe 0 bis 5. */
	UFUNCTION(Exec)
	void SLWanted(int32 Level);

	/** Kontostand in Credits. */
	UFUNCTION(Exec)
	void SLMoney(float Credits);

private:
	void Run(const FString& Line) const;
};
