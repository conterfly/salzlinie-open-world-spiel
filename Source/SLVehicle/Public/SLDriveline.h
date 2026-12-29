// Motor, Wandler und Automatikgetriebe. Reine Rechnung in SI-Einheiten, ohne Engine-Zustand.

#pragma once

#include "CoreMinimal.h"

/** Kennwerte aus USLVehiclePhys. Drehzahlen im Bogenmaß je Sekunde. */
struct SLVEHICLE_API FSLDrivelineSpec
{
	/** Drehmoment bei Vollgas. 0 über der Drehzahlgrenze. */
	double GetFullTorqueNm(double EngineRadS) const;

	/** Übersetzung vom Motor bis zum Rad. Gang -1 ist rückwärts und negativ, Gang 0 ist 0. */
	double GetRatio(int32 Gear) const;

	/** Je Vorwärtsgang, Achsantrieb eingerechnet. */
	TArray<double, TInlineAllocator<8>> Ratios;
	double ReverseRatio = 12.0;

	double IdleRadS = 84.0;
	double PeakRadS = 440.0;
	double LimitRadS = 690.0;
	double LaunchRadS = 270.0;
	double UpshiftRadS = 660.0;
	double EcoUpshiftRadS = 240.0;

	double IdleNm = 156.0;
	double PeakNm = 260.0;
	double LimitNm = 200.0;
	double BrakeNm = 60.0;
	double InertiaKgM2 = 0.15;

	double ShiftSec = 0.2;
	double Efficiency01 = 0.9;
	double DiffLockNm = 0.0;
};

/** Was der Antrieb in einem Teilschritt über die Räder wissen muss. */
struct FSLDriveLoad
{
	/** Mittlere Drehzahl der Antriebsräder, gewichtet mit ihrem Anteil am Moment. */
	double WheelRadS = 0.0;

	/** Summe über alle Räder aus Anteil² durch Trägheit. */
	double Mobility = 0.0;

	/** Summe über alle Räder aus Anteil mal Bodenmoment durch Trägheit. */
	double GroundRadS2 = 0.0;

	/** Obergrenze der Traktionshilfe für das Moment an den Rädern. */
	double MaxTorqueNm = UE_DOUBLE_BIG_NUMBER;
};

class SLVEHICLE_API FSLDriveline
{
public:
	/** Bei RoadWheelRadS > 0 rollt das Auto schon. Dann passt der Gang gleich zum Tempo. */
	void Reset(const FSLDrivelineSpec& Spec, double RoadWheelRadS = 0.0);

	/** Wählt die Fahrtrichtung: 1 vorwärts, -1 rückwärts. */
	void SetDirection(int32 Direction);

	/** Wählt den Gang nach Gas und Tempo auf der Straße. Durchdrehende Räder zählen nicht. */
	void ChooseGear(double DeltaSec, double RoadWheelRadS, double Throttle01, const FSLDrivelineSpec& Spec);

	/** Moment auf alle Antriebsräder zusammen nach DeltaSec, positiv vorwärts. PowerFactor senkt oder hebt die Kraft des Motors. */
	double Advance(double DeltaSec, double Throttle01, const FSLDriveLoad& Load, double PowerFactor, const FSLDrivelineSpec& Spec);

	/** Motor an oder aus. Aus heißt: keine Kraft, das Auto rollt frei. */
	void SetRunning(bool bOn) { bRunning = bOn; }

	int32 GetGear() const { return Gear; }
	bool IsShifting() const { return ShiftLeftSec > 0.0; }
	double GetEngineRadS() const { return EngineRadS; }

	/** Trägheit des Motors aus Sicht der Räder. 0, solange er nicht fest mit ihnen verbunden ist. */
	double GetCoupledInertiaKgM2(const FSLDrivelineSpec& Spec) const;

private:
	void StartShift(int32 NewGear, const FSLDrivelineSpec& Spec);

	int32 Gear = 1;
	double EngineRadS = 0.0;
	double ShiftLeftSec = 0.0;
	bool bCoupled = false;
	bool bRunning = true;

	/** Zeit seit dem letzten Schalten, gegen dauerndes Hin und Her. */
	double GearSec = 0.0;
};
