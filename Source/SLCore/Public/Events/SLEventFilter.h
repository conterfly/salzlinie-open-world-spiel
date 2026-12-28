// Umkreis, in dem ein Empfänger Ereignisse hören will.

#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"

class AActor;

/** Beispiel: FSLEventFilter::Around(*Guard, 5000.0) */
struct SLCORE_API FSLEventFilter
{
	/** Fester Ort. */
	static FSLEventFilter At(const FVector& CenterCm, double RadiusCm);

	/** Der Umkreis wandert mit. Ist der Actor zerstört, gilt sein letzter bekannter Ort. */
	static FSLEventFilter Around(const AActor& Actor, double RadiusCm);

	bool Accepts(const FVector& LocationCm);

private:
	TWeakObjectPtr<const AActor> Followed;
	FVector Center = FVector::ZeroVector;
	double RadiusSquared = 0.0;
};
