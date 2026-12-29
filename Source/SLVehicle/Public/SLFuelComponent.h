// Tank und Zündung eines Autos. Der Verbrauch folgt der Leistung, die der Motor gerade abgibt.

#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "SLFuelComponent.generated.h"

class USLCarModel;
class USLVehicleMovement;
struct FSLVehicleSpec;

UCLASS(ClassGroup = "SL")
class SLVEHICLE_API USLFuelComponent final : public UActorComponent
{
	GENERATED_BODY()

public:
	USLFuelComponent();

	/** Voller Tank, Motor aus. Movement gibt Leistung ab und bekommt die Zündung. */
	void Setup(const USLCarModel& Model, USLVehicleMovement& NewMovement);

	/** Ein Schritt. bWanted = jemand will fahren. Dann läuft der Motor, solange der Tank reicht. */
	void Step(double DeltaSec, bool bWanted);

	double GetLiters() const { return Liters; }
	double GetTankL() const { return TankL; }
	double GetFuel01() const { return Liters / TankL; }

	/** Tankt höchstens bis zum Rand und liefert, wie viel hineinging (Modul 087). */
	double Refuel(double MoreLiters);

	/** Für Spielstände und zum Testen. */
	void SetLiters(double NewLiters);

	/** Verbrauch in Litern je Stunde Spielzeit bei dieser Leistung, samt FuelGameFactor. */
	double GetLitersPerHour(double PowerW) const;

	/** Leistung, die der Motor gerade abgibt. 0 im Schub. */
	double GetPowerW() const;

private:
	/** Leistung für gleichmäßig 100 km/h auf ebener, trockener Straße. */
	static double GetCruisePowerW(const FSLVehicleSpec& Spec);

	UPROPERTY(Transient)
	TObjectPtr<USLVehicleMovement> Movement;

	double TankL = 50.0;
	double Liters = 50.0;
	double GameFactor = 1.0;
	double LitersPerJoule = 0.0;
	/** So lange ist der Tank schon leer. */
	double EmptySec = 0.0;
};
