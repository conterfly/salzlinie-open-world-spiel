// Schnittstelle ISLRoadGraph. Implementiert von Modul 011.

#pragma once

#include "CoreMinimal.h"
#include "SLTypes.h"
#include "Templates/Function.h"
#include "UObject/Interface.h"

#include "SLRoadGraph.generated.h"

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class USLRoadGraph : public UInterface
{
	GENERATED_BODY()
};

/** Straßennetz mit Spuren und Wegsuche. */
class SLCORE_API ISLRoadGraph
{
	GENERATED_BODY()

public:
	/** Nächste Fahrspur. LaneId ist INDEX_NONE, wenn es keine gibt. */
	virtual FSLLaneInfo GetNearestLane(FVector Location) const = 0;

	/** Wegpunkte von Start bis Ziel, leer ohne Verbindung. */
	virtual TArray<FVector> FindRoute(FVector From, FVector To) const = 0;

	/**
	 * Dasselbe ohne Wartezeit: Der Anbieter sucht im Hintergrund und ruft OnReady später im Game Thread auf, ohne Verbindung mit leerer Liste.
	 * Ohne eigene Umsetzung kommt die Antwort sofort.
	 */
	virtual void RequestRoute(FVector From, FVector To, TFunction<void(TArray<FVector>)> OnReady) const { OnReady(FindRoute(From, To)); }
};
