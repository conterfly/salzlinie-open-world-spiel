// Werte, die für alle Kameramodi gelten. Asset: /Game/SL/Render/029_Kamera/DA_CameraSettings

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"

#include "SLCameraSettings.generated.h"

class USLCameraMode;

UCLASS(BlueprintType)
class SLRENDER_API USLCameraSettings : public UDataAsset
{
	GENERATED_BODY()

public:
	/** nullptr, wenn kein Modus diesen Tag hat. */
	const USLCameraMode* FindMode(const FGameplayTag& Tag) const;

#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	/** Neue Modi hier eintragen. Der Tag steht im Modus selbst. SL.Camera.OnFoot muss dabei sein. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Modes", meta = (SLRequired))
	TArray<TObjectPtr<USLCameraMode>> Modes;

	/** Kürzere Zeiten werden angehoben, sonst wirkt der Wechsel wie ein Ruck. 0 im Aufruf heißt harter Schnitt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Blend", meta = (ClampMin = "0.05", ClampMax = "2"))
	float MinBlendSec = 0.25f;

	/** Längere Zeiten werden gekürzt. Gilt auch beim Ein- und Aussteigen und beim Wechsel der Figur. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Blend", meta = (ClampMin = "0.05", ClampMax = "2"))
	float MaxBlendSec = 0.6f;

	/** Schneller dreht sich das Bild nie, je Sekunde. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Blend", meta = (ClampMin = "90", ClampMax = "3600"))
	float MaxTurnDeg = 720.0f;

	/** Springt die Figur in einem Bild weiter als das, z. B. bei der Schnellreise, folgt ein harter Schnitt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Blend", meta = (ClampMin = "1", ClampMax = "1000"))
	float CutDistanceM = 20.0f;

	/** Kugel um die Kamera, die nie eine Wand berührt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "2", ClampMax = "50"))
	float RadiusCm = 12.0f;

	/** Vordere Schnittebene. Muss auch bei weitem Sichtfeld in die Kugel passen, sonst sieht man durch Wände. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "1", ClampMax = "10"))
	float NearClipCm = 5.0f;

	/** Schmalere Dinge wie Pfosten und Geländer halten die Kamera nicht auf. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "100"))
	float ThinObjectCm = 20.0f;

	/** Die vier Vorhersage-Strahlen gehen zu beiden Seiten um diesen und um den halben Winkel daneben. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0", ClampMax = "80"))
	float PredictAngleDeg = 24.0f;

	/** Zeitkonstante, mit der die Kamera vor einer nahen Wand schon einmal heranrückt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0.01", ClampMax = "2"))
	float PredictSec = 0.15f;

	/** Zeitkonstante, mit der die Kamera zurückfährt, sobald wieder Platz ist. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Collision", meta = (ClampMin = "0.01", ClampMax = "5"))
	float ReturnSec = 0.4f;

	/** Drehung je Zähler der Maus. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (ClampMin = "0.001", ClampMax = "1"))
	float MouseStepDeg = 0.07f;

	/** Drehung je Sekunde bei vollem Ausschlag des Sticks. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Look", meta = (ClampMin = "10", ClampMax = "720"))
	float StickTurnDeg = 200.0f;

	/** Nach dieser Zeit ist auch der größte Wechsel ins Dunkle bis auf 10 % ausgeglichen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "0.1", ClampMax = "30"))
	float BrightenSec = 3.0f;

	/** Dasselbe beim Wechsel ins Helle. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "0.1", ClampMax = "30"))
	float DarkenSec = 1.0f;

	/** Größter Wechsel: von der Mittagssonne mit 100.000 lx in einen Raum mit rund 1,5 lx. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "1", ClampMax = "20"))
	float ExposureRangeEv100 = 16.0f;

	/** So viele Blenden dunkler bleibt eine Mondnacht. Ohne das sieht sie aus wie ein trüber Tag. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "0", ClampMax = "6"))
	float NightDimEv100 = 2.0f;

	/** Ab dieser Helligkeit der Szene beginnt das Abdunkeln. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "-10", ClampMax = "20"))
	float NightStartEv100 = 3.0f;

	/** Ab dieser Helligkeit wirkt es voll. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Exposure", meta = (ClampMin = "-10", ClampMax = "20"))
	float NightFullEv100 = -2.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Effects", meta = (ClampMin = "0", ClampMax = "1"))
	float MotionBlur01 = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "SL|Effects", meta = (ClampMin = "0", ClampMax = "1"))
	float Vignette01 = 0.25f;
};
