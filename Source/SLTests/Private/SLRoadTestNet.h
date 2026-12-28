// Straßennetze für Tests ohne Karte: das von L_Veyara aus dem Straßenplan und Raster beliebiger Größe.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "SLRoadGraph.h"
#include "SLRoadPath.h"
#include "SLRoadTypes.h"

class FAutomationTestBase;

struct FSLRoadTestNet
{
	/** Netz von L_Veyara. Leer mit Fehler im Test, wenn Plan oder Assets fehlen. */
	static FSLRoadTestNet MakeVeyara(FAutomationTestBase& Test);

	/** Rechtwinkliges Raster aus Haupt- und Nebenstraßen, jede siebte Spalte ist eine Einbahnstraße nach Süden. */
	static FSLRoadTestNet MakeGrid(FAutomationTestBase& Test, int32 CountPerSide, double SpacingCm);

	/** Querprofil aus DA_RoadType_<Name>. Fehler im Test, wenn es fehlt. */
	static FSLRoadProfile LoadProfile(FAutomationTestBase& Test, const TCHAR* Name);

	/** Ampeln dieser Kreuzung: eine je Arm, auf dem Verkehr ankommt. */
	static int32 CountLights(const FSLJunctionRecord& Junction);

	/** Rechnet Mittellinien und Netz. */
	void Build();

	bool IsValid() const { return Graph.IsValid(); }

	/** Zufällige Stelle auf irgendeiner Spur, SideCm daneben. */
	FVector GetRandomPlace(FRandomStream& Random, double SideCm) const;

	FSLRoadRules Rules;
	TArray<FSLRoadRecord> Roads;
	TArray<FSLJunctionRecord> Junctions;

	/** Je Straße, von Build. */
	TArray<FSLRoadPath> Paths;
	TArray<FString> Problems;
	TSharedPtr<const FSLRoadGraph> Graph;
};

#endif
