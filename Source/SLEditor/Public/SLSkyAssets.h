// Legt die Inhalte von Modul 022 an: Wetterkarte, Wolkenrauschen, Sternenhimmel, Materialien und DA_CloudSettings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLCloudSettings;

struct SLEDITOR_API FSLSkyAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/022_Himmel-und-Wolken"); }

	/** Braucht DA_Sky_Fair aus SLSkyDef.csv. false mit Log-Fehler, wenn etwas fehlt. */
	static bool Build(FObjectSource Source);

	/** nullptr mit Log-Fehler, wenn das Asset fehlt. */
	static USLCloudSettings* LoadSettings();
};
