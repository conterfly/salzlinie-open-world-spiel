// Verlauf einer Erschütterung: ein Stoß, der abklingt.

#pragma once

#include "Camera/CameraShakeBase.h"
#include "CoreMinimal.h"

#include "SLCameraShakePattern.generated.h"

/** Dreht die Kamera nur und verschiebt sie nie, sonst könnte sie in eine Wand geraten. Werte lassen sich in einem Blueprint ändern. */
UCLASS()
class SLRENDER_API USLCameraShakePattern : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	/** Rest des Stoßes, 1 am Anfang, 0 am Ende. */
	float GetRest01() const;

	/** Ausschlag nach oben und unten bei Stärke 1. */
	UPROPERTY(EditAnywhere, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "10"))
	float PitchDeg = 2.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "10"))
	float YawDeg = 1.5f;

	UPROPERTY(EditAnywhere, Category = "SL|Camera", meta = (ClampMin = "0", ClampMax = "10"))
	float RollDeg = 1.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Camera", meta = (ClampMin = "1", ClampMax = "30"))
	float ShakeHz = 9.0f;

	UPROPERTY(EditAnywhere, Category = "SL|Camera", meta = (ClampMin = "0.05", ClampMax = "10"))
	float DurationSec = 0.6f;

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual void ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params, FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;

	/** Drehung zum jetzigen Zeitpunkt bei Stärke 1, abgeschwächt durch die Einstellung des Spielers. */
	FRotator GetRotation() const;

	float ElapsedSec = 0.0f;
};
