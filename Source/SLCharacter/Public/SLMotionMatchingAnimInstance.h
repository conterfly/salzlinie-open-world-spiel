// Animationsklasse für Figuren mit Skelett: spielt die Aufnahmen aus CHT_Locomotion ab. Ein AnimGraph ist nicht nötig,
// die Klasse kann direkt als Anim Class am Mesh stehen. Fuß-IK und vorgegebene Haltungen kommen aus USLLocomotionAnimInstance.

#pragma once

#include "CoreMinimal.h"
#include "SLLocomotionAnimInstance.h"
#include "SLMotionPlayer.h"

#include "SLMotionMatchingAnimInstance.generated.h"

UCLASS()
class SLCHARACTER_API USLMotionMatchingAnimInstance : public USLLocomotionAnimInstance
{
	GENERATED_BODY()

public:
	/** Laufende Aufnahme, für Anzeige und Tests. */
	const FSLMotionPlayer& GetPlayer() const { return Player; }

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual void NativeThreadSafeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	/** Länge der Beine im Skelett gegenüber FSLMotionSkeleton. */
	double MeasureLegs() const;

	FSLMotionPlayer Player;

	/** Kopie für den Worker Thread. */
	FSLMotionInput Input;
	double LegFactor = 1.0;

	/** false, solange die Aufnahmen laden. Dann zeigt das Skelett, was der AnimGraph liefert. */
	bool bPlays = false;
};
