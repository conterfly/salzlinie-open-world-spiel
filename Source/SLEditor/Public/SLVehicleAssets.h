// Legt die Inhalte von Modul 041 an: DA_TireCurve_Road, DA_VehiclePhys_Limousine und BP_Vehicle_Limousine.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLVehicleAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/Vehicle/041_Fahrphysik"); }

	/** false, wenn ein vorhandenes Asset nicht lesbar ist. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);
};
