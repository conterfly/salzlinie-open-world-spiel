// Gleiche Bedingungen für jeden eigenen Test: fester Zufallswert und im Editor genau 60 Bilder je Sekunde.
// Trägt am Ende jedes Tests die geöffnete Karte ein, Tools/TestReport.py übernimmt sie in den Bericht.

#pragma once

#include "CoreMinimal.h"

class FAutomationTestBase;

class FSLTestConditions
{
public:
	static constexpr int32 RandomSeed = 8;
	static constexpr double FrameSec = 1.0 / 60.0;

	/** Setzt beide Zufallsgeneratoren der Engine auf denselben Anfang. */
	static void SeedRandom(int32 Seed = RandomSeed);

	/** Sekunden seit dem Beginn des laufenden Tests, ohne Test 0. */
	static double GetTestSec();

	/** Warten Shader, Texturen oder Meshes noch auf ihre Berechnung? Bis dahin sind alle Leistungswerte falsch. */
	static bool AreAssetsCompiling();

	void Register();
	void Unregister();

private:
	void HandleTestStart(FAutomationTestBase* Test);
	void HandleTestEnd(FAutomationTestBase* Test);

	FDelegateHandle StartHandle;
	FDelegateHandle EndHandle;

	/** Einstellungen des Editors vor dem Test. */
	double OldFrameSec = 0.0;
	bool bOldFixedFrames = false;
	bool bFixedFrames = false;
};
