// Gangart einer Figur, z. B. Müde oder Betrunken: welche Aufnahmen sie nutzt und wie schnell sie ist.

#pragma once

#include "CoreMinimal.h"
#include "Data/SLDefinition.h"
#include "SLMovementTypes.h"

#include "SLLocomotionStyleDef.generated.h"

UCLASS(BlueprintType, meta = (SLIdDomain = "MotionStyle"))
class SLCHARACTER_API USLLocomotionStyleDef : public USLDefinition
{
	GENERATED_BODY()

public:
	/** Faktor auf das Tempo aus DA_Movement_Default. */
	float GetSpeedFactor(ESLGait Gait) const;

	/** Name der Gangart in SLMotionClips.csv. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Style")
	FName ClipStyle;

	/** Aufnahmen gelten auch seitenverkehrt. Aus bei Waffen, sonst wechselt die Hand, und beim Hinken, sonst wechselt das Bein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Style")
	bool bMirror = true;

	/** Die Arme halten diese Aufnahme fest, wenn die Beine eine andere Gangart nutzen, z. B. das Gewehr im Sprint. Leer = nein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Style")
	FName ArmsClip;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.2", ClampMax = "2"))
	float WalkSpeedFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.2", ClampMax = "2"))
	float JogSpeedFactor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Speed", meta = (ClampMin = "0.2", ClampMax = "2"))
	float SprintSpeedFactor = 1.0f;
};
