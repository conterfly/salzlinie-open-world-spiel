// Haltung, die ein anderes System einer Figur vorgibt, z. B. das Auto beim Einsteigen (Modul 050).

#pragma once

#include "CoreMinimal.h"

/**
 * Alle Lagen in der Welt. Seite 0 ist links, Seite 1 rechts.
 * Ein Gewicht von 0 überlässt den Körperteil der normalen Bewegung, 1 folgt ganz der Vorgabe.
 */
struct FSLBodyPose
{
	static constexpr int32 SideCount = 2;

	/** Mitte zwischen den Hüftgelenken. X zeigt nach vorn, Z zum Kopf. */
	FVector Hips = FVector::ZeroVector;
	FQuat HipsRotation = FQuat::Identity;
	double Hips01 = 0.0;

	/** Oberkörper gegenüber der Hüfte, nach vorn positiv. */
	double LeanDeg = 0.0;

	/** Mitte der Handfläche. Reicht der Arm nicht, beugt sich der Oberkörper vor. */
	FVector Hands[SideCount] = { FVector::ZeroVector, FVector::ZeroVector };
	double Hands01[SideCount] = { 0.0, 0.0 };

	/** Mitte der Sohle. */
	FVector Feet[SideCount] = { FVector::ZeroVector, FVector::ZeroVector };
	double Feet01 = 0.0;
};
