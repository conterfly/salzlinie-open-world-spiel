// Kennwerte eines Fahrzeugs in SI-Einheiten, einmal aus USLVehiclePhys berechnet und danach nur gelesen.

#pragma once

#include "CoreMinimal.h"
#include "SLDriveline.h"
#include "SLTireModel.h"

class USLVehiclePhys;

struct FSLWheelSpec
{
	/** Radmitte in Ruhelage, vom Schwerpunkt aus: X vorn, Y rechts, Z oben. */
	FVector MountM = FVector::ZeroVector;

	double RadiusM = 0.33;
	double InertiaKgM2 = 1.3;

	/** Last im Stand auf ebener Straße. */
	double StaticLoadN = 3700.0;

	/** Kraft je Meter Federweg. */
	double SpringNPerM = 28000.0;

	/** Kraft je m/s Federtempo. */
	double BumpDamping = 1500.0;
	double ReboundDamping = 2500.0;

	double BumpTravelM = 0.09;
	double DroopTravelM = 0.09;

	double BrakeNm = 0.0;
	double HandbrakeNm = 0.0;

	/** Seitenhalt im Vergleich zum Reifenmodell. */
	double SideGripFactor = 1.0;

	/** Anteil am Antriebsmoment. Die Summe aller Räder ist 1. */
	double DriveShare = 0.0;

	bool bSteered = false;
};

struct FSLAxleSpec
{
	/** Stellen in FSLVehicleSpec::Wheels */
	int32 Left = 0;
	int32 Right = 1;

	/** Kraft des Stabilisators je Meter Unterschied im Federweg. */
	double AntiRollNPerM = 0.0;
};

struct SLVEHICLE_API FSLVehicleSpec
{
	static FSLVehicleSpec Make(const USLVehiclePhys& Phys);

	/** Größter Einschlag der Räder bei diesem Tempo, im Bogenmaß. */
	double GetMaxSteerRad(double SpeedMs) const;

	double MassKg = 1500.0;

	/** Um die Achsen X (Wanken), Y (Nicken) und Z (Gieren). */
	FVector InertiaKgM2 = FVector(550.0, 2300.0, 2500.0);

	/** Schwerpunkt, vom Punkt auf der Straße unter der Mitte des Radstands aus. */
	FVector MassCenterM = FVector(0.14, 0.0, 0.55);

	/** Achsen der ersten und letzten Räder, für die Lenkgeometrie. */
	double WheelbaseM = 2.8;

	double DragAreaM2 = 0.7;
	double SideDragAreaM2 = 2.2;

	TArray<FSLWheelSpec, TInlineAllocator<4>> Wheels;
	TArray<FSLAxleSpec, TInlineAllocator<2>> Axles;
	FSLTireSpec Tire;
	FSLDrivelineSpec Driveline;

	double PedalSec = 0.1;

	/** Zielwerte von ABS und Traktionshilfe als Schlupf in Fahrtrichtung. */
	double AbsSlip = 0.075;
	double TractionSlip = 0.085;

	double MaxSteerRad = 0.61;
	double FastSteerRad = 0.14;
	double SteerLimitMs = 41.7;
	double SteerFalloff = 2.5;
	double SteerInSec = 0.45;
	double SteerOutSec = 0.25;
	double Ackermann01 = 0.6;

	/** Nachgeben der gelenkten Räder, wenn die Seitenkraft so groß ist wie die Radlast im Stand. */
	double SteerYieldRad = 0.026;
};
