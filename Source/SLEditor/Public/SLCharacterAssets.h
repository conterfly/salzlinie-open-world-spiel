// Legt die Inhalte von Modul 031 an: DA_Movement_Default und BP_Character_Mara.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLCharacterAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	/** Liefert den Blueprint mit diesem Asset-Namen, abgeleitet von ParentClass. */
	using FBlueprintSource = TFunctionRef<UObject*(UClass* ParentClass, const FString& Name)>;

	static FString GetFolder() { return TEXT("/Game/SL/Character/031_Laufen"); }

	/** false mit Log-Fehler, wenn ein Asset nicht lesbar oder die CSV-Datei fehlerhaft ist. */
	static bool Build(FObjectSource Source, FBlueprintSource BlueprintSource);
};
