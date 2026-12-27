// Haltungen beim Ein- und Aussteigen, aus der Zeit gerechnet. Alles in cm vom Nullpunkt des Fahrzeugs aus.
// Beim Aussteigen laufen dieselben Bewegungen rückwärts.

#pragma once

#include "CoreMinimal.h"
#include "SLBodyPose.h"

class USLSeatLayout;
class USLVehicleSeatComponent;

/** Ein Bild der Bewegung. */
struct FSLEntryStep
{
	/** Mitte der Kapsel. */
	FVector Center = FVector::ZeroVector;

	/** Blickrichtung der Figur. */
	double YawDeg = 0.0;

	double DoorDeg = 0.0;
	FSLBodyPose Pose;

	/** So genau muss die Haltung stimmen, während eine Montage den Körper bewegt: 0 überlässt alles der Montage. */
	double Correct01 = 1.0;
};

class FSLEntryPoses
{
public:
	/** Muss vor allen anderen Aufrufen kommen. StandCenter ist die Mitte der Kapsel neben der Tür. */
	void Setup(const USLVehicleSeatComponent& NewSeats, int32 NewDoor, double NewDoorLimitDeg, const FVector& NewStandCenter);

	/** Von hier geht die Figur die letzten Zentimeter zum Griff. Ohne Aufruf steht sie schon richtig. */
	void StartFrom(const FVector& Center, double YawDeg);

	/** Griff fassen, Tür aufziehen, in die Öffnung treten. Dauert es länger als OpenSec, hält die Hand so lange den Griff. */
	FSLEntryStep Open(double Sec, double TotalSec) const;

	/** Hinsetzen, 0 bis 1. */
	FSLEntryStep Sit(double Time01) const;

	/** Tür zuziehen, Hände ans Lenkrad, 0 bis 1. */
	FSLEntryStep Close(double Time01) const;

	/** Vom Sitz hinter der Tür hinüber zum Fahrersitz, 0 bis 1. */
	FSLEntryStep Slide(double Time01) const;

	/** Am Steuer. */
	FSLEntryStep Drive(double WheelDeg) const;

	/** Durchs Fenster nach Target klettern, 0 bis 1. Upright ist die Haltung am Ende, Out das Fenster: -1 links, 1 rechts. */
	FSLEntryStep Climb(double Time01, const FVector& Target, const FQuat& Upright, double Out) const;

	/** Tür aufstoßen und abspringen, 0 bis 1. */
	FSLEntryStep Jump(double Time01) const;

	/** Auf dem Boden Ground um RollDeg nach vorn überschlagen. Curl01 ist 1 zusammengerollt und 0 aufrecht. Alles in der Welt. */
	static FSLBodyPose Tumble(const FVector& Ground, const FQuat& Heading, double RollDeg, double Curl01, double Weight01);

	/** Hand, die den Türgriff fasst. 0 ist links. */
	int32 GetDoorHand() const { return Side < 0.0 ? 0 : 1; }

	/** Bis zu diesem Winkel hält die Hand den Griff fest. */
	static constexpr double GripUntilDeg = 25.0;

	/** So lange braucht die Hand bis zum Griff. */
	static constexpr double ReachSec = 0.2;

private:
	/** Sitzende Figur, Hände am Lenkrad oder auf den Beinen. */
	FSLEntryStep MakeSeated(const FVector& Hips, const FVector& Feet, bool bAtWheel, double WheelDeg) const;

	/** Haltung beim Überschlag, im selben Raum wie Hips und Heading. */
	static FSLBodyPose MakeTumble(const FVector& Hips, const FQuat& Heading, double RollDeg, double Curl01, double Weight01);

	/** Hand auf dem Oberschenkel. */
	static FVector GetLapCm(const FVector& Hips, int32 Hand);

	/** Punkt auf dem Weg zu Target, der noch in Reichweite der Hand liegt. */
	static FVector LimitReach(const FSLBodyPose& Pose, int32 Hand, const FVector& Target);

	const USLVehicleSeatComponent* Seats = nullptr;
	const USLSeatLayout* Layout = nullptr;
	int32 Door = 0;
	double Side = -1.0;
	double DoorLimitDeg = 0.0;
	FVector Handle = FVector::ZeroVector;

	FVector StandCenter = FVector::ZeroVector;
	FVector OpeningCenter = FVector::ZeroVector;
	double StandYawDeg = 0.0;

	FVector StartCenter = FVector::ZeroVector;
	double StartYawDeg = 0.0;
};
