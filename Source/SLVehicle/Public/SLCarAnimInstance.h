// Bewegt Räder, Türen, Klappen, Scheiben, Lenkrad und Nadeln eines Automodells. Braucht kein eigenes Animation Blueprint.

#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"
#include "SLCarAnimInstance.generated.h"

/** Ein Knochen dreht sich um seinen Ursprung und rückt ein Stück weiter, beides in den Achsen des Skeletal Mesh. */
struct FSLBoneMove
{
	FName Bone;
	FQuat Turn = FQuat::Identity;
	FVector ShiftCm = FVector::ZeroVector;
	/** Nicht zu sehen, z. B. eine herausgeschlagene Scheibe. */
	bool bHidden = false;
};

UCLASS(Transient)
class SLVEHICLE_API USLCarAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

protected:
	/** Game Thread: kopiert nur, gerechnet wird danach. */
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
};
