// Legt die Inhalte von Modul 042 an: je Auto DA_VehiclePhys_*, DA_Car_* und BP_Car_*, dazu Reifen und Lacke.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLCarAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/Vehicle/042_Autos"); }

	/** Ordner im Projekt mit den Tabellen. */
	static FString GetSourceFolder() { return TEXT("SourceData/042_Autos"); }

	/** false mit Log-Fehler, wenn eine Tabelle fehlerhaft oder ein vorhandenes Asset nicht lesbar ist. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);
};
