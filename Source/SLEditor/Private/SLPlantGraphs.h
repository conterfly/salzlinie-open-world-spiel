// Baut die drei PCG-Graphen: Gelände -> SL Plants -> je Pflanzengruppe ein Static Mesh Spawner.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantTypes.h"

class UPCGGraph;
class USLVegetationSettings;

struct FSLPlantGraphs
{
	/** Füllt einen leeren Graphen. false mit Log-Fehler, wenn ein Knoten fehlt. */
	static bool Fill(UPCGGraph& Graph, ESLPlantSet Set, USLVegetationSettings& Settings);

	/** Ab hier zeichnet die Engine eine Gruppe nicht mehr, in cm. */
	static int32 GetViewCm(ESLPlantGroup Group);

	/** Kantenlänge der Stücke, in denen Gras im Spiel entsteht. */
	static constexpr int32 GrassCellCm = 3200;
};
