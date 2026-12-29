// Legt die Inhalte von Modul 023 an: Klimatabellen, Regentropfen, Blitzkanäle und DA_WeatherSettings.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

struct SLEDITOR_API FSLWeatherAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/023_Wetter"); }

	/** Kein Mastermaterial: Es gibt davon genau eins, für genau ein Mesh. */
	static constexpr const TCHAR* FallMaterialName = TEXT("M_Precipitation");

	/** Braucht DA_Weather_* aus SLWeatherDef.csv und M_Emissive, MPC_World und RT_RoofMap aus Modul 025. false mit Log-Fehler, wenn etwas fehlt. */
	static bool Build(FObjectSource Source);
};
