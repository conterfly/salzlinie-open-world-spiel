// Legt Aufnahmen, Schema, Datenbanken und Auswahl für Modul 034 aus SourceData/034_Motion-Matching an.

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class USLMotionClips;

struct SLEDITOR_API FSLMotionAssets
{
	/** Liefert das Objekt mit diesem Asset-Namen. bOutFill = true, wenn es neu ist und befüllt werden soll. */
	using FObjectSource = TFunctionRef<UObject*(UClass* Class, const FString& Name, bool& bOutFill)>;

	static FString GetFolder() { return TEXT("/Game/SL/Character/034_Motion-Matching"); }

	/** Die Gangarten DA_MotionStyle_* müssen schon da sein. */
	static bool Build(FObjectSource Source);

	/** Liest SLMotionClips.csv und Motion.slmotion. false mit Log-Fehler, wenn eine Datei fehlt oder falsch ist. */
	static bool ReadClips(USLMotionClips& Clips);
};
