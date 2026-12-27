// Animationswerte zu Fuß für ABP_Character. Nach dem AnimGraph rücken Becken und Füße auf den Boden
// und die Hände dorthin, wo ein anderes Modul sie haben will, z. B. ans Lenkrad.

#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"
#include "SLBodyPose.h"
#include "SLMovementTypes.h"

#include "SLLocomotionAnimInstance.generated.h"

/** Knochen eines Arms. */
USTRUCT()
struct FSLArmBones
{
	GENERATED_BODY()

	/** So weit liegt die Mitte der Handfläche vor dem Handgelenk. */
	static constexpr double PalmCm = 9.0;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName UpperArm;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName LowerArm;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FName Hand;
};

/**
 * Elternklasse von ABP_Character. Der AnimGraph braucht nur BS_Locomotion mit Direction und Speed,
 * die Fuß-IK rechnet diese Klasse danach selbst. Alle Werte sind auch in thread-sicheren Funktionen lesbar.
 */
UCLASS()
class SLCHARACTER_API USLLocomotionAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	USLLocomotionAnimInstance();

	/** Mitte der Handfläche in der Welt aus der letzten gerechneten Pose. Seite 0 ist links. */
	FVector GetPalmLocation(int32 Side) const;

	/** Standard sind die Namen von MetaHuman und den Mannequins der Engine. */
	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FSLArmBones LeftArm;

	UPROPERTY(EditDefaultsOnly, Category = "SL|Bones")
	FSLArmBones RightArm;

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
