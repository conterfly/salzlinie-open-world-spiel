// Legt die Inhalte von Modul 027 an: Lichtprofile, Leuchten, BP_StreetLamp, BP_StreetLamp_Sodium und DA_NightLightSettings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLLightDef;
class USLNightLightSettings;

struct SLEDITOR_API FSLNightLightAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/027_Nachtlicht"); }

	/** Braucht die Lichtdefinitionen aus SLLightDef.csv und MI_Metal aus Modul 013. false mit Log-Fehler, wenn etwas fehlt. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);

	/** Name ohne DA_Light_. nullptr mit Log-Fehler, wenn das Asset fehlt. */
	static USLLightDef* LoadLight(const TCHAR* Name);

	/** Klasse von BP_StreetLamp oder BP_StreetLamp_Sodium. nullptr mit Log-Fehler, wenn der Blueprint fehlt. */
	static UClass* LoadLampClass(bool bSodium);

	static USLNightLightSettings* LoadSettings();
};
