// Legt die Inhalte von Modul 021 an: DA_LightSettings und BP_SkyRig.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLLightAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/021_Beleuchtung"); }

	/** false mit Log-Fehler, wenn ein Asset nicht lesbar oder die CSV-Datei fehlerhaft ist. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);

	/** Klasse von BP_SkyRig. nullptr mit Log-Fehler, wenn der Blueprint fehlt. */
	static UClass* LoadSkyRigClass();
};
