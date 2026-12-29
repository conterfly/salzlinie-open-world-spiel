// Weg einer Figur: die letzte Sekunde gemerkt, die nächste aus Eingabe und Bewegung vorhergesagt.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"

#include "SLTrajectoryComponent.generated.h"

/** Orte und Blickrichtungen von einer Sekunde vor bis einer Sekunde nach jetzt, in der Welt. */
struct SLCHARACTER_API FSLTrajectory
{
	/** Weiter voraus reagierte die Figur träge. */
	static constexpr double RangeSec = 1.0;
	static constexpr int32 StepCount = 30;
	static constexpr double StepSec = RangeSec / StepCount;

	struct FSample
	{
		FVector2D LocationCm = FVector2D::ZeroVector;

		/** Ohne Sprung bei 180 Grad */
		double YawDeg = 0.0;
	};

	/** Steht seit jeher still an diesem Ort. */
	void Reset(const FVector& LocationCm, double YawDeg);

	/** Sec von -1 bis 1, außerhalb gilt der letzte bekannte Wert. */
	FSample Get(double Sec) const;

	/** Index 0 ist jetzt. */
	FSample Past[StepCount + 1];
	FSample Future[StepCount + 1];

	/** Tempo, das die Figur am Ende der Vorhersage hat. */
	FVector2D GoalCmPerSec = FVector2D::ZeroVector;
};

UCLASS(ClassGroup = "SL")
class SLCHARACTER_API USLTrajectoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Merkt sich die Figur und sagt ihren Weg voraus. Wer den Weg braucht, ruft das einmal je Bild auf. */
	void Advance(double DeltaTime);

	const FSLTrajectory& GetTrajectory() const { return Trajectory; }

private:
	void Remember(double DeltaTime, const FVector& LocationCm, double YawDeg, const FVector& BaseStepCm);

	FSLTrajectory Trajectory;

	/** Zeit seit dem letzten festen Eintrag in Past. */
	double SinceSampleSec = 0.0;
	bool bStarted = false;
};
