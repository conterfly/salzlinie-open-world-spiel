// Schnittstelle ISLVehicleSim. Implementiert von Modul 041, 045, 046, 047.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "UObject/Interface.h"

#include "SLVehicleSim.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLVehicleSim : public UInterface
{
	GENERATED_BODY()
};

/** Fahrsimulation eines Fahrzeugs, kapselt das experimentelle Chaos-Plugin. */
class SLCORE_API ISLVehicleSim
{
	GENERATED_BODY()

public:
	/** Setzt die Eingaben für den nächsten Simulationsschritt. */
	virtual void SetInput(FSLVehicleInput Input) = 0;

	/** Zustand nach dem letzten Simulationsschritt. */
	virtual FSLVehicleState GetState() const = 0;
};
