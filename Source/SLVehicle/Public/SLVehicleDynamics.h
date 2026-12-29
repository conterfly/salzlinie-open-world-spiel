// Fahrdynamik eines Autos auf Rädern: Federung, Reifen, Antrieb, Bremsen und Lenkung.
// Rechnet nur mit Zahlen in SI-Einheiten. Lage, Tempo und Boden kommen von außen, Kraft und Moment gehen nach außen.

#pragma once

#include "CoreMinimal.h"
#include "SLDriveline.h"

struct FSLAxleSpec;
struct FSLVehicleSpec;
struct FSLWheelSpec;

/** Boden unter einem Rad als Ebene. */
struct FSLWheelGround
{
	/** Punkt auf der Ebene, vom Schwerpunkt aus, in Weltachsen. */
	FVector PointM = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;

	/** Reibwert mit Nässe, 1,0 = griffiger Asphalt. */
	double Friction = 1.0;
	double RollingResistance = 0.013;
	bool bHit = false;
};

/** Bewegung des Schwerpunkts in Weltachsen. */
struct FSLBodyMotion
{
	FQuat Rotation = FQuat::Identity;
	FVector VelocityMs = FVector::ZeroVector;
	FVector AngularRadS = FVector::ZeroVector;
};

struct FSLVehicleControls
{
	/** -1 bis 1. Negativ heißt: bremsen und danach rückwärts fahren. */
	double Throttle = 0.0;
	double Brake01 = 0.0;
	double Steer = 0.0;
	double Handbrake01 = 0.0;
	bool bAbs = true;
	bool bTractionControl = true;
	bool bEngineOn = true;
	FVector WindMs = FVector::ZeroVector;
};

/** Zustand der Technik. 1,0 ist neuwertig. Schaden (048) und Tuning greifen hier ein. */
struct FSLVehicleCondition
{
	double PowerFactor = 1.0;
	double BrakeFactor = 1.0;

	/** So weit zieht die Lenkung zur Seite, positiv nach rechts. */
	double SteerPullRad = 0.0;

	/** Reibwert je Rad, z. B. 0,55 bei einem platten Reifen. Fehlende Räder gelten als neuwertig. */
	TArray<double, TInlineAllocator<4>> GripFactor;
};

struct FSLVehicleForces
{
	FVector ForceN = FVector::ZeroVector;

	/** Um den Schwerpunkt, in Weltachsen. */
	FVector TorqueNm = FVector::ZeroVector;
};

/** Zustand eines Rades für Anzeige, Ton und Animation. */
struct FSLWheelMotion
{
	/** Schlupf in Fahrtrichtung und quer dazu, siehe USLTireModel. */
	FVector2D Slip = FVector2D::ZeroVector;

	/** Kraft am Boden in Fahrtrichtung und quer dazu. */
	FVector2D ForceN = FVector2D::ZeroVector;

	/** Tempo über dem Boden in Fahrtrichtung und quer dazu. */
	FVector2D GroundMs = FVector2D::ZeroVector;

	double LoadN = 0.0;

	/** Federweg aus der Ruhelage, positiv eingefedert. */
	double TravelM = 0.0;
	double SteerRad = 0.0;
	double SpinRadS = 0.0;

	/** Drehlage, 0 bis 2 Pi. */
	double SpinRad = 0.0;

	/** Schlupf im Verhältnis zum besten Schlupf. Über 1 rutscht der Reifen hörbar. */
	double SlipShare = 0.0;

	/** Rest einer Bordsteinkante, die der Reifen noch nicht ganz erklommen hat. */
	double EdgeM = 0.0;

	bool bGrounded = false;
	bool bAbsActive = false;
};

class SLVEHICLE_API FSLVehicleDynamics
{
public:
	/** Auto steht in Ruhelage mit laufendem Motor. */
	/** Räder, Motor und Lenkung stehen still. Bei ForwardMs ungleich 0 rollen die Räder schon mit diesem Tempo, sonst quietschten sie los. */
	void Reset(const FSLVehicleSpec& Spec, double ForwardMs = 0.0);

	/**
	 * Rechnet DeltaSec in SubstepCount Teilschritten und liefert die mittlere Kraft und das mittlere Moment dieser Zeit, ohne Schwerkraft.
	 * GravityMs2 braucht nur die Vorausrechnung der eigenen Bewegung.
	 */
	FSLVehicleForces Advance(double DeltaSec, int32 SubstepCount, double GravityMs2, const FSLBodyMotion& Body, TConstArrayView<FSLWheelGround> Ground,
		const FSLVehicleControls& Controls, const FSLVehicleCondition& Condition, const FSLVehicleSpec& Spec);

	TConstArrayView<FSLWheelMotion> GetWheels() const { return Wheels; }
	const FSLDriveline& GetDriveline() const { return Driveline; }

	/** Lenkung von -1 bis 1, wie weit das Lenkrad wirklich gedreht ist. */
	double GetSteer() const { return Steer; }

	/** Gas, das der Motor bekommt. Beim Bremsen mit negativem Gas 0. */
	double GetThrottle01() const { return Throttle01; }

	/** Fußbremse, auch wenn sie das stehende Auto von selbst hält. */
	double GetBrake01() const { return Brake01; }

private:
	/** Alles, was in einem Teilschritt gleich bleibt oder sich mit ihm weiterbewegt. */
	struct FStep;

	/** Was ein Rad zwischen Kraftberechnung und Drehzahl merken muss. */
	struct FWheelTorque
	{
		double GroundNm = 0.0;
		double BrakeNm = 0.0;
		double InertiaKgM2 = 1.0;
		double DriveCapNm = 0.0;
	};

	void UpdateControls(const FStep& Step);
	void SteerWheels(const FStep& Step);
	void FindEdges(const FStep& Step);
	void UpdateLoads(FStep& Step);
	void PushWheel(int32 Index, FStep& Step);
	void LimitSlip(int32 Index, const FStep& Step);
	void SpinWheels(const FStep& Step);
	void MoveBody(FStep& Step) const;

	static double GetTravelM(const FSLWheelSpec& Wheel, const FSLWheelGround& Ground, const FStep& Step);

	TArray<FSLWheelMotion, TInlineAllocator<4>> Wheels;
	TArray<FWheelTorque, TInlineAllocator<4>> Torques;
	FSLDriveline Driveline;
	double Throttle01 = 0.0;
	double Brake01 = 0.0;
	double Handbrake01 = 0.0;
	double Steer = 0.0;
	bool bHasGround = false;
};
