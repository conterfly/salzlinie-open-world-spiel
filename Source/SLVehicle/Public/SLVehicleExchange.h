// Austausch zwischen Game Thread und Physik-Thread. Beide Seiten kopieren unter einer Sperre, keine liest fremden Speicher.

#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "SLVehicleDynamics.h"
#include "UObject/WeakObjectPtrTemplates.h"

class UPhysicalMaterial;

/** Auftrag an die Physik. Er gilt für alle Physik-Schritte eines Bildes. */
struct FSLVehicleOrders
{
	FSLVehicleControls Controls;
	FSLVehicleCondition Condition;

	struct FSurface
	{
		double Friction = 1.0;
		double RollingResistance = 0.013;
	};

	/** Untergrund je Rad. */
	TArray<FSurface, TInlineAllocator<4>> Surfaces;

	/** Teilschritte der Fahrdynamik je Physik-Schritt. */
	int32 SubstepCount = 1;

	/** Den Boden nur in jedem wievielten Physik-Schritt neu suchen. */
	int32 TraceInterval = 1;

	/** Jede Änderung setzt Räder, Motor und Lenkung in den Stand zurück. */
	uint32 ResetCount = 0;

	/** Tempo nach vorn beim Zurücksetzen. Ein geladenes Auto rollt damit einfach weiter. */
	double ResetForwardMs = 0.0;
};

/** Zustand eines Rades nach dem letzten Physik-Schritt. */
struct FSLWheelReadout
{
	FSLWheelMotion Motion;

	/** Berührpunkt in der Welt, in cm. Nur gültig, wenn das Rad Boden hat. */
	FVector ContactCm = FVector::ZeroVector;
	FVector Normal = FVector::UpVector;
	TWeakObjectPtr<UPhysicalMaterial> Material;
};

/** Messwerte aus der Physik nach dem letzten Physik-Schritt. */
struct FSLVehicleReadout
{
	TArray<FSLWheelReadout, TInlineAllocator<4>> Wheels;
	double EngineRpm = 0.0;

	/** -1 rückwärts, ab 1 vorwärts. */
	int32 Gear = 1;

	/** So weit ist das Lenkrad wirklich gedreht, -1 bis 1. */
	double Steer = 0.0;
	double Throttle01 = 0.0;
	double Brake01 = 0.0;
};

class SLVEHICLE_API FSLVehicleExchange
{
public:
	void SetOrders(const FSLVehicleOrders& NewOrders);
	FSLVehicleOrders GetOrders() const;

	void SetReadout(const FSLVehicleReadout& NewReadout);
	FSLVehicleReadout GetReadout() const;

private:
	mutable FCriticalSection Lock;
	FSLVehicleOrders Orders;
	FSLVehicleReadout Readout;
};
