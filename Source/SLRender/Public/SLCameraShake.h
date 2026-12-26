// Kameraerschütterung für Aufprall, Explosion und Treffer.

#pragma once

#include "Camera/CameraShakeBase.h"
#include "CoreMinimal.h"

#include "SLCameraShake.generated.h"

/**
 * Stärke 0 bis 1 ist der Scale-Wert der Engine. In SLRender: ASLPlayerCameraManager::PlayShake.
 * Andere Module starten sie über APlayerController::ClientStartCameraShake mit der Klasse aus ihren Daten.
 */
UCLASS()
class SLRENDER_API USLCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	USLCameraShake(const FObjectInitializer& ObjectInitializer);

	/** Stärke, die gerade noch wirkt. */
	float GetRemainingStrength01() const;
};
