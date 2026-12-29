// Sucht in der geöffneten Karte alle Stellen, an denen Regenwasser stehen bleibt, und legt sie als Senkenkarten ab (Modul 026).
//
// Aufruf im Editor: Tools > Salzlinie > Build Puddle Masks oder Konsolenbefehl sl.Puddle.Build
// Nach jeder Änderung an Straßen oder Gelände wiederholen. Vorhandene Senkenkarten werden ersetzt.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"

#include "SLPuddleTool.generated.h"

class UWorld;
struct FSLPuddleGround;

UCLASS()
class SLEDITOR_API USLPuddleTool : public UObject
{
	GENERATED_BODY()

public:
	/** Ersetzt alle Senkenkarten der Karte. Liefert die Zahl der Kacheln mit Pfützen. false mit Grund, wenn es keinen Boden gibt. */
	static bool Build(UWorld& World, int32& OutTileCount, FString& OutProblem);

	/** Misst den Boden von oben. Tile wie in USLPuddleMask, dazu auf jeder Seite MarginCount Zellen. */
	static FSLPuddleGround Measure(const UWorld& World, const FIntPoint& Tile, int32 MarginCount, const FBox& Bounds);

	/** Für den Menüpunkt und den Konsolenbefehl: Ergebnis ins Log und als Hinweis im Editor. */
	static void RunFromMenu();
};
