// Legt die Inhalte von Modul 013 an: Materialinstanzen, Bauteile und DA_BuildingKit.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class UMaterialInstanceConstant;

struct SLEDITOR_API FSLBuildingAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/013_Gebaeude"); }

	/** Braucht die Physical Materials aus FSLTerrainAssets::Build und die Mastermaterialien aus FSLMaterialAssets::Build. false mit Log-Fehler, wenn etwas nicht anlegbar ist. */
	static bool Build(FObjectSource Source);

	/**
	 * Hängt MI_*, die noch an M_Facade oder M_WindowInterior hängen, an die Mastermaterialien von Modul 025 und füllt sie neu nach der Tabelle.
	 * Speichert nichts. false mit Log-Fehler, wenn etwas fehlt.
	 */
	static bool RefillMaterials(TArray<UMaterialInstanceConstant*>& OutChanged);
};
