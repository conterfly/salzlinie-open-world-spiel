// Legt die Inhalte von Modul 007 an: 20 Orte rund um den Straßenblock von Modul 013 für sl.Teleport.To.

#pragma once

#include "CoreMinimal.h"
#include "Debug/SLDebugPlace.h"

struct SLEDITOR_API FSLTeleportTable
{
	static FString GetFolder() { return TEXT("/Game/SL/Core/007_Debug-Werkzeuge"); }

	/** Aus den Maßen von Modul 013 berechnet, damit die Orte zum Block passen. Die Mitte des Blocks liegt im Ursprung. */
	static TArray<FSLDebugPlace> GetPrototypePlaces();
};
