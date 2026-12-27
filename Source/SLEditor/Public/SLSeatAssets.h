// Legt die Inhalte von Modul 050 an: DA_SeatLayout_Sedan.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLSeatAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Vehicle/050_Ein-und-Aussteigen"); }

	/** false, wenn ein vorhandenes Asset nicht lesbar ist. */
	static bool Build(FObjectSource Source);
};
