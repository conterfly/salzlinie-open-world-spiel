// Einstellungen der Weltuhr. Asset: /Game/SL/Core/002_Architektur/DA_ClockSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"

#include "SLClockSettings.generated.h"

UCLASS(BlueprintType)
class SLCORE_API USLClockSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Uhrzeit bei Spielbeginn, in Stunden. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Clock", meta = (ClampMin = "0", ClampMax = "23"))
	int32 StartHour = 8;

	/** Dauer eines Spieltags bei Zeitfaktor 1, in echten Minuten. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Clock", meta = (ClampMin = "1", ClampMax = "1440"))
	float MinutesPerDay = 48.0f;
};
