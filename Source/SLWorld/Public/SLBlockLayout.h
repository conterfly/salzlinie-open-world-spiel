// Straße und Grundstücke eines Baublocks. Reine Logik ohne Actor.
//
// Ursprung ist die Mitte des Blocks auf Höhe der Fahrbahn. Seite 0 zeigt nach +Y.

#pragma once

#include "CoreMinimal.h"
#include "SLBuildingTypes.h"

class USLBuildingDef;

struct SLWORLD_API FSLBlockLayout
{
	/**
	 * Hof, Gehwege, Bordsteine und Fahrbahn rund um den Block, mit je einer Ausfahrt an den kurzen Seiten.
	 * Ohne Fahrbahn endet der Block am eigenen Bordstein, die Straßen kommen dann vom Straßennetz (011).
	 */
	static TArray<FSLPlacedPart> BuildStreet(bool bWithRoad = true);

	/**
	 * Reiht die Gebäude um den Block, von außen gesehen immer nach rechts, beginnend links auf Seite 0.
	 * Alle müssen gleich tief sein und jede Seite genau füllen. false mit Grund, wenn das nicht aufgeht.
	 */
	static bool PlaceBuildings(TConstArrayView<const USLBuildingDef*> Buildings, TArray<FTransform>& OutPlaces, FString& OutProblem);
};
