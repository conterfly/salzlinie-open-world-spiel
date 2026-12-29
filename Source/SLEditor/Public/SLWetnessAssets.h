// Legt DA_WetnessSettings aus Modul 026 an. Material Functions und Karten baut FSLMaterialAssets mit.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLWetnessAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/026_Nasse-Oberflaechen"); }

	/** Braucht die Materialien aus FSLMaterialAssets::Build. false mit Log-Fehler, wenn etwas fehlt. */
	static bool Build(FObjectSource Source);
};
