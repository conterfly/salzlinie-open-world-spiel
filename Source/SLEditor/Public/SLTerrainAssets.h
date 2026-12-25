// Legt die Inhalte von Modul 009 an: Physical Materials, Layer Infos, DA_SurfaceTable und M_Landscape.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class ULandscapeLayerInfoObject;
class UMaterial;

struct SLEDITOR_API FSLTerrainAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/009_Terrain"); }

	/** false mit Log-Fehler, wenn ein Asset nicht lesbar oder die CSV-Datei fehlerhaft ist. */
	static bool Build(FObjectSource Source);

	/** LI_* in der Reihenfolge von FSLSurfaceTypes. Leer mit Log-Fehler, wenn eins fehlt. */
	static TArray<ULandscapeLayerInfoObject*> LoadLayerInfos();

	/** nullptr mit Log-Fehler, wenn M_Landscape fehlt. */
	static UMaterial* LoadMaterial();
};
