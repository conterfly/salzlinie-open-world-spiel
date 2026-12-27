// Payloads der Ereignisse, die nur Einzelwerte oder Wertepaare tragen.
// Alle anderen Ereignisse verwenden die Structs aus SLTypes.h.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/ObjectPtr.h"

#include "SLEventPayloads.generated.h"

class AActor;

/** SL.Event.Time.HourChanged */
USTRUCT(BlueprintType)
struct SLCORE_API FSLHourPayload
{
	GENERATED_BODY()

	/** Neue Stunde, 0 bis 23. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	int32 Hour = 0;
};

/** SL.Event.Character.Switched */
USTRUCT(BlueprintType)
struct SLCORE_API FSLCharacterPayload
{
	GENERATED_BODY()

	/** Kennung der neuen Figur. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	FName CharacterId;
};

/** SL.Event.Vehicle.Entered und SL.Event.Vehicle.Exited */
USTRUCT(BlueprintType)
struct SLCORE_API FSLVehiclePayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	TObjectPtr<AActor> Vehicle = nullptr;
};

/** SL.Event.Wanted.LevelChanged */
USTRUCT(BlueprintType)
struct SLCORE_API FSLWantedPayload
{
	GENERATED_BODY()

	/** Neue Fahndungsstufe, 0 bis 5. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	int32 Level = 0;
};

/** SL.Event.Mission.StateChanged */
USTRUCT(BlueprintType)
struct SLCORE_API FSLMissionPayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	FName MissionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	ESLMissionState State = ESLMissionState::Locked;
};

/** SL.Event.Save.Completed */
USTRUCT(BlueprintType)
struct SLCORE_API FSLSavePayload
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	bool bSuccess = false;
};

/** SL.Event.UI.Message */
USTRUCT(BlueprintType)
struct SLCORE_API FSLMessagePayload
{
	GENERATED_BODY()

	/** Schon übersetzt, höchstens ein kurzer Satz. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SL|Event")
	FText Text;
};
