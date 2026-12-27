// Platz rund um ein Auto: neben den Türen, auf dem Boden und auf dem Weg zur Tür. Alle Orte in der Welt.

#pragma once

#include "CollisionQueryParams.h"
#include "CoreMinimal.h"

class ACharacter;
class ASLVehicle;
class USLSeatLayout;
struct FSLDoorSpec;

/** Nur für einen Aufruf gedacht, hält Verweise auf Auto und Figur. */
class FSLEntrySpace
{
public:
	FSLEntrySpace(const ASLVehicle& InVehicle, const ACharacter& InCharacter);

	/** Freier Platz neben der Tür in cm. Mehr, als sie ganz offen braucht, wird nicht gemessen. */
	double GetDoorSpaceCm(const FSLDoorSpec& Door) const;

	/** So weit geht die Tür bei diesem Platz auf. */
	double GetDoorLimitDeg(const FSLDoorSpec& Door, double SpaceCm) const;

	/** Boden an dieser Stelle, auf dem die Figur stehen kann. false bei Abgrund, tiefem Wasser, Steilhang oder ohne Platz. */
	bool FindStand(const FVector& Spot, FVector& OutFeet) const;

	/** Fußweg um das Auto herum bis Goal. Der erste Punkt ist das nächste Ziel. false, wenn alles versperrt ist. */
	bool FindRoute(const FVector& Goal, TArray<FVector>& OutRoute) const;

	/** Freie Stelle für den Ausstieg durchs Fenster: 6 Punkte rund ums Auto, sonst das Dach. OutSide ist 0 auf dem Dach, sonst -1 links und 1 rechts. */
	bool FindClimbSpot(FVector& OutFeet, double& OutSide) const;

private:
	/** true, wenn die Kapsel der Figur hier frei steht. */
	bool HasRoom(const FVector& Feet) const;

	/** true, wenn die Figur geradeaus von einer Stelle zur anderen kommt. */
	bool IsWayFree(const FVector& FromFeet, const FVector& ToFeet) const;

	const ASLVehicle& Vehicle;
	const ACharacter& Character;
	const USLSeatLayout& Layout;
	FCollisionQueryParams Params;

	/** Ort und Blickrichtung des Autos ohne Neigung, dazu sein Umriss in diesem Raum. */
	FTransform Frame;
	FBox Footprint;
};
