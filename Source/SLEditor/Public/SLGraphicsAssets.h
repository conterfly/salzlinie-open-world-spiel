// Legt DA_QualityPresets aus den drei CSV-Dateien in SourceData/030_Grafikeinstellungen an (Modul 030).

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLQualityPresets;

struct SLEDITOR_API FSLGraphicsAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Render/030_Grafikeinstellungen"); }

	/** Ordner der CSV-Dateien und der Vorschaubilder. */
	static FString GetSourceFolder();

	static bool Build(FObjectSource Source);

	/** Liest Optionen, Stufen und Szenen. false mit Log-Fehler, wenn eine Datei fehlt oder falsch ist. */
	static bool Fill(USLQualityPresets& Presets);

	static USLQualityPresets* LoadPresets();
};
