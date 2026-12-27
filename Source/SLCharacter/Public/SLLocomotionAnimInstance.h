// Animationswerte zu Fuß für ABP_Character. Nach dem AnimGraph rücken Becken und Füße auf den Boden.

#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"
#include "SLMovementTypes.h"

#include "SLLocomotionAnimInstance.generated.h"

/**
 * Elternklasse von ABP_Character. Der AnimGraph braucht nur BS_Locomotion mit Direction und Speed,
 * die Fuß-IK rechnet diese Klasse danach selbst. Alle Werte sind auch in thread-sicheren Funktionen lesbar.
 */
UCLASS()
class SLCHARACTER_API USLLocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Waagerechtes Tempo in cm/s, für die Achse Tempo von BS_Locomotion. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "SL|Locomotion")
	float Speed = 0.0f;

	/** Laufrichtung gegenüber der Blickrichtung des Körpers, -180 bis 180 Grad, nach rechts positiv. */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "SL|Locomotion")
	float Direction = 0.0f;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "SL|Locomotion")
	ESLGait Gait = ESLGait::Jog;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "SL|Locomotion")
	bool bIsMoving = false;

	/** Im Sprung oder im Fall */
	UPROPERTY(Transient, BlueprintReadOnly, Category = "SL|Locomotion")
	bool bIsFalling = false;

protected:
	/** Game Thread: kopiert nur, gerechnet wird danach. */
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	/** Worker Thread: liest ausschließlich die Kopien. */
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;

	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	FVector VelocityCmPerSec = FVector::ZeroVector;
	double BodyYawDeg = 0.0;
};
