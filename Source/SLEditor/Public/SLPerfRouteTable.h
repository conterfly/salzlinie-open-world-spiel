// Legt die Strecke der Messroute von Modul 008 fest: 20 Punkte auf der Straßenmitte rund um den Block von L_M1.

#pragma once

#include "CoreMinimal.h"

struct SLEDITOR_API FSLPerfRouteTable
{
	/** Aus den Maßen von Modul 013 berechnet. Die Mitte des Blocks liegt im Ursprung. */
	static TArray<FVector> GetM1Points();
};
