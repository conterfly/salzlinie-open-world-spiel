// Schreibt während einer Aufnahme des CSV Profilers die Rechenzeit je Budgetkategorie in die Spalten SLBudget/Ai, SLBudget/Physics usw.
// Tools/PerfGate.py vergleicht sie mit DA_PerfBudgets.

#pragma once

#include "CoreMinimal.h"

class SLCORE_API FSLBudgetCsv
{
public:
	/** Einmal je Bild. true, solange aufgenommen wird: Dann gehören die Zähler von FSLTimingScope der Aufnahme. */
	bool Update();

private:
	bool bCapturing = false;
};
