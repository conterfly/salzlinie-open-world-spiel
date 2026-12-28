// Baut Straßen nach Plan, rechnet sie neu und prüft das Netz.
//
// Konsolenbefehle im Editor, sie wirken auf die geöffnete Karte:
// sl.Road.Rebuild      baut alle geladenen Straßen, das Netz und das Spurnetz neu
// sl.Road.Check        nennt offene Enden, zu enge Kurven, zu steile Strecken und veraltete Straßen
// sl.Road.FitTerrain   zieht das Gelände an die Straßen heran

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLRoadTool.generated.h"

class ASLRoadNetwork;
class USLRoadPlan;
class UWorld;

UCLASS()
class SLEDITOR_API USLRoadTool : public UObject
{
	GENERATED_BODY()

public:
	/** Kreuzungen und Ampeln in L_Veyara (Modul 011). */
	static constexpr int32 PlannedJunctionCount = 30;
	static constexpr int32 PlannedLightCount = 60;

	/** Länge aller Straßen in L_Veyara, mindestens (Modul 011). */
	static constexpr double MinPlannedLengthCm = 600000.0;

	/** Stellt Kreuzungen, Ampeln und Straßen auf. nullptr mit Grund, wenn die Karte schon Straßen hat: Handarbeit wird nie überschrieben. */
	static ASLRoadNetwork* Build(UWorld& World, const USLRoadPlan& Plan, FString& OutProblem);

	/** Stellt die Baublöcke des Plans zwischen die Straßen, ohne eigene Fahrbahn. */
	static bool PlaceBlocks(UWorld& World, const USLRoadPlan& Plan, FString& OutProblem);

	/** Baut alles Geladene neu und entfernt Einträge, deren Actor es nicht mehr gibt. Liefert die Zahl der Straßen und Kreuzungen. */
	static int32 Rebuild(UWorld& World);

	/** Leer, wenn alle Enden verbunden sind und jede Straße ihre Vorgaben erfüllt. */
	static TArray<FString> FindProblems(UWorld& World);
};
