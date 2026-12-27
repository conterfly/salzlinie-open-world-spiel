// Rechnet ein Bein aus zwei Knochen, für die Platzhalter-Figur und für das Skelett. Ein Arm geht genauso, mit dem Ellenbogen als Knie.

#pragma once

#include "CoreMinimal.h"

struct SLCHARACTER_API FSLLegMath
{
	/** Fuß und Knie nach dem Beugen. */
	struct FPose
	{
		FVector Knee = FVector::ZeroVector;

		/** Gleich dem Ziel, wenn das Bein lang genug ist. */
		FVector Ankle = FVector::ZeroVector;
	};

	/** Beugt das Knie in Richtung KneeDirection. Ein zu weites Ziel erreicht das gestreckte Bein nicht. */
	static FPose Solve(const FVector& Hip, const FVector& AnkleTarget, const FVector& KneeDirection, double ThighCm, double ShinCm);

	/** Höchste Lage der Hüfte über derselben Stelle, bei der das Bein den Knöchel noch erreicht. */
	static double GetMaxHipHeightCm(const FVector& Hip, const FVector& Ankle, double ThighCm, double ShinCm);
};
