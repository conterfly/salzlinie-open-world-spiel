// Legt die Testkarte L_Test_Template an: Boden 100 x 100 m, BP_SkyRig, Startplatz und ein Funktionstest, der die Karte prüft.
//
// Konsolenbefehl im Editor: sl.Map.CreateTest
// Mit „sl.Map.CreateTest Quit“ beendet sich der Editor danach selbst, so ruft ihn Tools/CreateMap.ps1 auf.
// Steht in SLTests, weil SLEditor die Klasse ASLFunctionalTest nicht kennt.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

class UWorld;

struct FSLTestMapTool
{
	/** Liegt in einem Ordner, den DefaultGame.ini vom Spielpaket ausschließt. */
	static constexpr const TCHAR* MapPackageName = TEXT("/Game/SL/Core/008_Automatische-Tests/Testkarten/L_Test_Template");

	/** Stellt alles in eine leere Karte. false mit Grund, wenn etwas fehlt. */
	static bool Fill(UWorld& World, FString& OutProblem);
};

#endif
