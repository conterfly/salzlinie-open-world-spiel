// Was der Pflanzenverteiler aus der Karte wissen muss: Straßen, Gebäude und Bordsteine. Nur auf dem Game Thread sammeln.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantClearings.h"
#include "SLPlantTypes.h"

class UWorld;

struct SLWORLD_API FSLPlantSite
{
	FSLPlantClearings Clearings;

	/** Rund um jeden Baublock vier gerade Bordsteine. */
	TArray<FSLPlantCurb> Curbs;

	/** Alles, was gerade geladen ist und höchstens ReachCm neben Area liegt. */
	static FSLPlantSite Collect(const UWorld& World, const FBox2D& Area, double ReachCm);

	/** Bordsteine eines Baublocks an dieser Stelle. */
	static void AddCurbs(const FTransform& Block, TArray<FSLPlantCurb>& OutCurbs);
};
