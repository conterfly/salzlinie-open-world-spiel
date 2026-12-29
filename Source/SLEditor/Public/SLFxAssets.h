// Legt die Inhalte von Modul 028 an: Bildfolgen, Vierecke, Materialien und DA_FxSettings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLFxDef;
class USLFxSettings;

struct SLEDITOR_API FSLFxAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/028_Partikel"); }

	/** Braucht DA_Fx_* aus SLFxDef.csv, DA_SurfaceTable und die Karten aus Modul 025. Das Rechnen der Bildfolgen dauert etwa zwei Minuten. */
	static bool Build(FObjectSource Source);

	/** Name ohne DA_Fx_. nullptr mit Log-Fehler, wenn das Asset fehlt. */
	static USLFxDef* LoadEffect(const FString& Name);

	static USLFxSettings* LoadSettings();
};
