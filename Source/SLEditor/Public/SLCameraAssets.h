// Legt die Inhalte von Modul 029 an: DA_CameraSettings und je Modus ein DA_CameraMode_<Name>.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLCameraAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/029_Kamera"); }

	/** false mit Log-Fehler, wenn ein Asset nicht lesbar oder die CSV-Datei fehlerhaft ist. */
	static bool Build(FObjectSource Source);
};
