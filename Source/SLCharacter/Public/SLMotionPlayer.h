// Spielt Aufnahmen für eine Figur ab: sucht zehnmal je Sekunde die passende Stelle, blendet weich über und hält stehende Füße fest.
// Rechnet nur mit eigenen Daten und kann deshalb im Worker Thread laufen.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "SLFootIKComponent.h"
#include "SLMotionChooser.h"
#include "SLMotionClips.h"
#include "SLMotionSkeleton.h"
#include "SLTrajectoryComponent.h"

class USLLocomotionStyleDef;
struct FSLMotionFeatures;

/** Bewegung der Figur in einem Bild. */
struct FSLMotionInput
{
	double DeltaTime = 0.0;

	/** Punkt zwischen den Füßen in der Welt. */
	FVector LocationCm = FVector::ZeroVector;
	double YawDeg = 0.0;

	/** Tempo über Grund, also ohne das eines Fahrzeugs, auf dem die Figur steht. */
	FVector VelocityCmPerSec = FVector::ZeroVector;

	/** Weg, den der Boden selbst in diesem Bild zurücklegt. */
	FVector BaseStepCm = FVector::ZeroVector;

	FSLTrajectory Trajectory;

	/** Muss IsReady() erfüllen. */
	const USLMotionChooser* Motion = nullptr;

	/** nullptr = die erste Gangart aus Motion. */
	const USLLocomotionStyleDef* Style = nullptr;

	FGameplayTag Surface;
	bool bInAir = false;

	/** Länge der Beine im Verhältnis zum Standardskelett. */
	double LegFactor = 1.0;
};

struct FSLMotionResult
{
	struct FFoot
	{
		/** Fußgelenk im Raum der Figur, für ebenen Boden. */
		FVector AnkleCm = FVector::ZeroVector;

		/** Gelenk am Ballen im Raum der Figur. Um diesen Punkt dreht sich der Fuß. */
		FVector BallCm = FVector::ZeroVector;

		/** Drehung des Fußes im Raum der Figur. */
		FQuat Rotation = FQuat::Identity;

		/** Drehung der Zehen. Sie bleiben flach, wenn die Ferse abhebt. */
		FQuat ToeRotation = FQuat::Identity;

		/** Mitte unter dem Ballen in der Welt, auf Höhe der Figur. */
		FVector SoleCm = FVector::ZeroVector;

		/** So hoch ist der Ballen über dem Boden. */
		double LiftCm = 0.0;

		/** Trägt Gewicht und bleibt am Platz. */
		bool bPlanted = false;
	};

	/** Haltung vor der Korrektur der Füße. */
	FSLMotionPose Pose;

	/** Dieselbe Haltung im Raum der Figur, schon mit der richtigen Beinlänge. */
	FSLMotionGlobals Body;
	FFoot Feet[FSLMotionSkeleton::SideCount];

	/** Mitte der Sohle für den Abdruck im Boden, auf Höhe der Figur. */
	FSLFootContact GetContact(int32 Side, const FSLMotionInput& Input) const;
};

class SLCHARACTER_API FSLMotionPlayer
{
public:
	/** Beginnt beim nächsten Advance ohne Übergang neu, z. B. nach dem Aussteigen. */
	void Reset() { bStarted = false; }

	const FSLMotionResult& Advance(const FSLMotionInput& Input);

	const FSLMotionResult& GetResult() const { return Result; }

	/** Laufende Stelle in den Aufnahmen. */
	const FSLMotionPlace& GetPlace() const { return Place; }

	ESLMotionState GetState() const { return State; }

	/** Wechsel der Aufnahme und Suchen seit Reset, für Anzeige und Tests. */
	int32 GetJumpCount() const { return JumpCount; }
	int32 GetSearchCount() const { return SearchCount; }

private:
	/** Unterschied zur neuen Aufnahme, der gedämpft auf 0 geht. */
	struct FOffset
	{
		FVector Value = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;

		void Decay(double DeltaTime, double HalfSec);
	};

	struct FFoot
	{
		/** Fester Punkt des Ballens in der Welt. */
		FVector2D AnchorCm = FVector2D::ZeroVector;
		double AnchorYawDeg = 0.0;
		bool bPlanted = false;

		/** Abstand zur Aufnahme, solange der Fuß nicht steht. */
		FVector2D OffsetCm = FVector2D::ZeroVector;
		double OffsetYawDeg = 0.0;

		/** Fortschritt eines Schritts, der den Fuß wieder unter die Figur holt. 1 = keiner. */
		double Fix01 = 1.0;
		FVector2D FixOffsetCm = FVector2D::ZeroVector;
		double FixOffsetYawDeg = 0.0;

		/** Höhe des Ballens über dem Boden im letzten Bild. */
		double LiftCm = 0.0;

		/** So viel fehlte dem Bein im letzten Bild bis zum Fuß. */
		double MissingCm = 0.0;
	};

	void Start(const FSLMotionInput& Input);

	ESLMotionState FindState(const FSLMotionInput& Input) const;

	/** Merkmale, die die Figur jetzt haben will, normalisiert. */
	FSLMotionFeatures MakeQuery(const FSLMotionInput& Input) const;

	void Search(const FSLMotionInput& Input);

	/** Haltung der Aufnahme. Arms ist INDEX_NONE oder die Aufnahme, aus der die Arme kommen. */
	static void GetPose(const USLMotionClips& Clips, const FSLMotionPlace& Where, int32 Arms, FSLMotionPose& OutPose);

	/** Wechselt die Aufnahme. Der Unterschied zur bisherigen Haltung klingt danach ab. */
	void JumpTo(const USLMotionClips& Clips, const FSLMotionPlace& NewPlace, int32 NewArmsClip);

	/** Passt Tempo und Schrittlänge der Aufnahme an die Figur an. */
	void UpdateSpeed(const FSLMotionInput& Input);

	void UpdatePose(const FSLMotionInput& Input);
	void UpdateFeet(const FSLMotionInput& Input);

	/** Hebt die Ferse, wenn das Bein nicht reicht. Rückgabe ist, was danach noch fehlt. */
	static double RollHeel(const FVector& Hip, double LegCm, FSLMotionResult::FFoot& Foot);

	/** Ob die laufende Stelle zur Auswahl gehört. */
	bool IsAllowed(const USLMotionChooser::FResult& Choice, const USLMotionClips& Clips) const;

	FSLMotionPlace Place;
	ESLMotionState State = ESLMotionState::Stop;

	/** Aufnahme, aus der die Arme kommen, oder INDEX_NONE. */
	int32 ArmsClip = INDEX_NONE;

	double RateFactor = 1.0;
	double StrideFactor = 1.0;

	double SinceSearchSec = 0.0;
	FVector2D SearchedGoalCmPerSec = FVector2D::ZeroVector;
	FName SearchedStyle;

	FOffset Joints[FSLMotionPose::JointCount];
	FOffset Pelvis;

	FFoot Feet[FSLMotionSkeleton::SideCount];

	/** So viel tiefer steht der Körper, damit beide Beine reichen. */
	double DropCm = 0.0;

	/** 1 = in der Luft */
	double Air01 = 0.0;

	FSLMotionResult Result;
	int32 JumpCount = 0;
	int32 SearchCount = 0;
	bool bStarted = false;
};
