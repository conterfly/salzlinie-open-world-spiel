// Legt die Inhalte von Modul 015 an: 244 gewachsene Pflanzen aus 45 Arten, ihre Materialien, DA_VegetationSettings und die drei PCG-Graphen.

#pragma once

#include "CoreMinimal.h"
#include "SLPlantTypes.h"
#include "Templates/Function.h"

class UPCGGraph;
class UStaticMesh;
class USLVegetationDef;
class USLVegetationSettings;

struct SLEDITOR_API FSLVegetationAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/015_Vegetation"); }

	/**
	 * Legt ein Mesh mit diesem Asset-Namen an, ruft Fill auf, speichert und gibt den Speicher gleich wieder frei. Gibt es das Mesh schon,
	 * passiert nichts. Alle Pflanzen zusammen haben 75 Millionen Dreiecke, auf einmal passen sie in keinen Arbeitsspeicher.
	 */
	using FMeshStore = TFunctionRef<bool(const FString& Name, TFunctionRef<bool(UStaticMesh& Mesh)> Fill)>;

	/** Meshes und Materialien. Danach kommen die Arten aus der CSV-Datei, sie verweisen darauf. Braucht M_Foliage aus Modul 025. */
	static bool BuildMeshes(FObjectSource Source, FMeshStore Store);

	/** Einstellungen und PCG-Graphen. Braucht die Arten. false mit Log-Fehler, wenn etwas nicht anlegbar ist. */
	static bool BuildSettings(FObjectSource Source);

	/** nullptr mit Log-Fehler, wenn es fehlt. Name wie „CoastPine“. */
	static USLVegetationDef* LoadSpecies(const FString& Name);
	static USLVegetationSettings* LoadSettings();
	static UPCGGraph* LoadGraph(ESLPlantSet Set);

	/** PCG_Forest, PCG_Meadow oder PCG_StreetTrees. */
	static const TCHAR* GetGraphName(ESLPlantSet Set);
};
