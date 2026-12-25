// Einstellbare Eingabewerte. Standard aus USLInputConfig, Spielerwerte in USLKeybindSettings.

#pragma once

#include "CoreMinimal.h"

#include "SLInputTuning.generated.h"

USTRUCT(BlueprintType)
struct SLCORE_API FSLInputTuning
{
	GENERATED_BODY()

	static constexpr float MinStickDeadZone = 0.05f;
	static constexpr float MaxStickDeadZone = 0.40f;
	static constexpr float MinStickExponent = 1.0f;
	static constexpr float MaxStickExponent = 3.0f;
	static constexpr float MinHoldTime = 0.15f;
	static constexpr float MaxHoldTime = 0.60f;

	/** Ausschlag, bis zu dem der Stick als losgelassen gilt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SL|Input", meta = (ClampMin = "0.05", ClampMax = "0.40"))
	float StickDeadZone01 = 0.15f;

	/** Exponent der Antwortkurve. 1 ist linear, höher heißt feiner in der Mitte. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SL|Input", meta = (ClampMin = "1.0", ClampMax = "3.0"))
	float StickExponent = 1.5f;

	/** Grenze zwischen Tippen und Halten, in Sekunden. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category = "SL|Input", meta = (ClampMin = "0.15", ClampMax = "0.60", Units = "s"))
	float HoldTimeSec = 0.25f;

	/** Kopie mit allen Werten im erlaubten Bereich. */
	FSLInputTuning GetClamped() const;
};
