// Erzeugt Schritte aus Tempo und Richtung, ohne Animationsdaten. Aufgesetzte Füße bleiben fest auf ihrem Platz.

#pragma once

#include "CoreMinimal.h"

/** Bewegung der Figur in einem Bild. */
struct FSLStepInput
{
	/** Punkt zwischen den Füßen in der Welt. */
	FVector Location = FVector::ZeroVector;

	/** Tempo über Grund, also ohne das eines Fahrzeugs, auf dem die Figur steht. */
	FVector VelocityCmPerSec = FVector::ZeroVector;

	/** Weg, den der Boden selbst in diesem Bild zurücklegt. */
	FVector BaseStep = FVector::ZeroVector;

	double YawDeg = 0.0;
	bool bInAir = false;
};

struct FSLFootStep
{
	/** Ort der Sohle in der Welt. Die Höhe bestimmt der Boden. */
	FVector Location = FVector::ZeroVector;

	/** So hoch schwingt der Fuß über dem Boden. */
	double LiftCm = 0.0;

	double YawDeg = 0.0;
	bool bPlanted = false;
};

/** Der linke Fuß führt, der rechte folgt einen halben Doppelschritt später. */
class SLCHARACTER_API FSLStepCycle
{
public:
	static constexpr int32 FootCount = 2;

	/** Stellt beide Füße nebeneinander. */
	void Reset(const FSLStepInput& Input);

	void Advance(double DeltaTime, const FSLStepInput& Input);

	const FSLFootStep& GetFoot(int32 Index) const { return Feet[Index].Step; }

	/** Lage im Doppelschritt, 0 bis 1. Beim Aufsetzen des linken Fußes 0. */
	double GetPhase01() const { return Phase01; }

private:
	struct FFoot
	{
		FSLFootStep Step;

		/** Lage beim Abheben. Nach einer Störung hebt ein Fuß auch mitten in der Luft neu ab. */
		FVector StartLocation = FVector::ZeroVector;
		double StartYawDeg = 0.0;
		double StartLiftCm = 0.0;

		/** Lage des Fußes im Doppelschritt beim Abheben */
		double StartPhase01 = 0.0;

		/** Fortschritt des Schwungs */
		double Swing01 = 1.0;

		/** Lage im Doppelschritt im letzten Bild */
		double LastPhase01 = 0.0;
	};

	static FVector GetRestLocation(const FSLStepInput& Input, int32 Index);
	static void LiftOff(FFoot& Foot, double FootPhase01);

	/** Wählt den Fuß für den ersten Schritt. */
	void StartMoving(const FVector& Direction, double Stance01);

	void AdvanceMoving(const FSLStepInput& Input, double SpeedCmPerSec, double DeltaTime);
	void AdvanceStanding(const FSLStepInput& Input, double DeltaTime);
	void AdvanceInAir(const FSLStepInput& Input, double DeltaTime);

	/** Setzt den Fuß auf seine Bahn zwischen Abheben und Ziel. */
	static void Swing(FFoot& Foot, const FVector& Target, double YawDeg, double LiftCm);

	FFoot Feet[FootCount];
	double Phase01 = 0.0;
	bool bWasMoving = false;
};
