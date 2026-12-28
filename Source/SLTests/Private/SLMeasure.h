// Misst einen Wert in 10 Läufen und wertet ihn aus (Master 6.4). Für Zeiten im Test, nicht für Messläufe mit Kamera.
//
//   const FSLMeasure Cost = FSLMeasure::TimeMs([&Work]() { Work.Run(); });
//   Cost.Check(*this, TEXT("Rechenzeit"), TEXT("ms"), 0.2);

#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"

class FAutomationTestBase;

struct FSLMeasure
{
	static constexpr int32 DefaultRunCount = 10;

	/** Größere Abweichungen zwischen den Läufen meldet Check als Hinweis, denn dann hat etwas anderes den Rechner gestört. */
	static constexpr double MaxDeviationPct = 5.0;

	int32 RunCount = 0;
	double Mean = 0.0;

	/** Standardabweichung der Stichprobe, geteilt durch Anzahl minus 1. */
	double Deviation = 0.0;
	double Min = 0.0;
	double Max = 0.0;

	/** Abweichung in Prozent vom Mittel. */
	double GetDeviationPct() const;

	/** Abstand zwischen größtem und kleinstem Wert in Prozent vom Mittel. */
	double GetSpreadPct() const;

	/** Kennzahlen einer Zahlenreihe. Eine leere Reihe ergibt lauter Nullen. */
	static FSLMeasure Summarize(TConstArrayView<double> Values);

	/** Ruft GetValue je Lauf einmal auf. Ein Aufruf davor wärmt nur auf und zählt nicht. */
	static FSLMeasure Repeat(TFunctionRef<double()> GetValue, int32 InRunCount = DefaultRunCount);

	/** Dauer von Work in ms. */
	static FSLMeasure TimeMs(TFunctionRef<void()> Work, int32 InRunCount = DefaultRunCount);

	/** Rot, wenn das Mittel über MaxMean liegt. Schreibt alle Kennzahlen in den Testbericht. */
	bool Check(FAutomationTestBase& Test, const TCHAR* What, const TCHAR* Unit, double MaxMean) const;
};
