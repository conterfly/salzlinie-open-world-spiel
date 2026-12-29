// Schnittstelle ISLLitHouse. Implementiert von Gebäuden (Modul 013), benutzt vom Nachtlicht (Modul 027).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"

#include "SLLitHouse.generated.h"

class UPrimitiveComponent;

/** Gleiche Fensterteile eines Hauses. */
struct FSLHouseWindows
{
	UPrimitiveComponent* Component = nullptr;

	/** Schaufenster und Ladentür: hell, solange der Laden offen hat. */
	bool bIsShop = false;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLLitHouse : public UInterface
{
	GENERATED_BODY()
};

/** Ein Haus, in dem abends Licht brennt. */
class SLCORE_API ISLLitHouse
{
	GENERATED_BODY()

public:
	/** Alle Bauteile mit Glas. */
	virtual TArray<FSLHouseWindows> GetWindows() const = 0;

	/** Mitte des Ladenschilds in Weltkoordinaten, X zeigt zur Straße. Nicht gesetzt ohne Laden. */
	virtual TOptional<FTransform> GetSignPlace() const = 0;
};
