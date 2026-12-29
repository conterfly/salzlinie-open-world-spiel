// Sucht in der geöffneten Karte alle Stellen, an denen Regenwasser stehen bleibt, und legt sie als Senkenkarten ab (Modul 026).
//
// Aufruf im Editor: Tools > Salzlinie > Build Puddle Masks oder Konsolenbefehl sl.Puddle.Build
// Nach jeder Änderung an Straßen oder Gelände wiederholen. Vorhandene Senkenkarten werden ersetzt.

#pragma once

#include "CoreMinimal.h"
#include "Math/Interval.h"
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

	/** Misst den Boden einer Kachel von oben, dazu auf jeder Seite einen Rand. Weit neben Areas bleibt er unbekannt. */
	static FSLPuddleGround Measure(const UWorld& World, const FIntPoint& Tile, TConstArrayView<FBox2D> Areas, const FDoubleInterval& HeightsCm);

	/** Für den Menüpunkt: wirkt auf die geöffnete Karte, das Ergebnis steht im Log. */
	static void RunFromMenu();
};
