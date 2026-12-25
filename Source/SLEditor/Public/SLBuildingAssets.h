// Legt die Inhalte von Modul 013 an: Materialien, Bauteile und DA_BuildingKit.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLBuildingAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/World/013_Gebaeude"); }

	/** Braucht die Physical Materials aus FSLTerrainAssets::Build. false mit Log-Fehler, wenn etwas nicht anlegbar ist. */
	static bool Build(FObjectSource Source);
};
