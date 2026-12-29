// Was Pflanzen zur Seite schiebt: Körper, vor denen Äste ausweichen, und Stöße, von denen ein Stamm wackelt. Reine Rechnung ohne Grafikkarte.

#pragma once

#include "CoreMinimal.h"

/** Ein Körper, dem Zweige ausweichen. Autos melden zwei davon, vorn und hinten. */
struct FSLPlantPusher
{
	/** Erkennt denselben Körper im nächsten Bild wieder. Wird nie benutzt, um auf ihn zuzugreifen. */
	uint64 Key = 0;
	FVector Place = FVector::ZeroVector;
	double RadiusCm = 0.0;
};

class SLWORLD_API FSLPlantMotion
{
public:
	/** Plätze im Material. Es zählen die Körper, die der Kamera am nächsten sind. */
	static constexpr int32 PushCount = 6;

	/** Ein Schritt. Found darf mehr Körper enthalten, als Platz haben. */
	void Advance(double Seconds, const FVector& ViewLocation, TArray<FSLPlantPusher> Found);

	/** Stößt die Pflanze an, die hier steht. ImpulseNs ist Masse mal Tempo. */
	void Bump(const FVector2D& Foot, const FVector2D& Direction, double ImpulseNs);

	/** XYZ = Ort, W = Halbmesser. Unbenutzte Plätze sind 0. */
	FLinearColor GetPush(int32 Index) const;

	/** XY = Fuß der Pflanze, ZW = so weit steht ihre Spitze gerade zur Seite. */
	FLinearColor GetShake() const;

private:
	/** Zweige sind träge: Sie weichen im Gehen sofort aus und schwingen nach, wenn jemand stehen bleibt oder abbiegt. */
	struct FPush
	{
		FSLPlantPusher Body;
		FVector LastPlace = FVector::ZeroVector;
		FVector Shown = FVector::ZeroVector;
		FVector ShownVelocity = FVector::ZeroVector;
	};

	TArray<FPush, TInlineAllocator<PushCount>> Pushes;

	FVector2D ShakeFoot = FVector2D::ZeroVector;
	FVector2D ShakeWay = FVector2D::ZeroVector;
	double ShakeSec = 0.0;
};
