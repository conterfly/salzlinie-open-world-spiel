// Zeitmessung eines Systems: Spalte im CSV Profiler und Anteil in der Leistungsanzeige (sl.Debug.Overlay).
//
//   SL_TIMING_SCOPE(SLVehicle, Update, Physics);
//
// Erster Wert: CSV-Kategorie des Moduls. Zweiter: Name der Spalte. Dritter: Budgetkategorie aus ESLPerfCategory.
// Der CSV Profiler gibt seine Werte im laufenden Spiel nicht her, deshalb misst FSLTimingScope daneben selbst.

#pragma once

#include "CoreMinimal.h"
#include "Perf/SLPerfCategory.h"
#include "ProfilingDebugging/CsvProfiler.h"

/** Zählt die Zeit bis zum Ende des Blocks. Liegt eine Messung in einer anderen, zählt jede Zeit nur einmal. Jeder Thread darf messen. */
class SLCORE_API FSLTimingScope
{
public:
	explicit FSLTimingScope(ESLPerfCategory InCategory);
	~FSLTimingScope();

	FSLTimingScope(const FSLTimingScope&) = delete;
	FSLTimingScope& operator=(const FSLTimingScope&) = delete;

	/** Rechenzeit einer Kategorie seit dem letzten Aufruf, über alle Threads. Setzt den Zähler auf 0. */
	static double TakeMs(ESLPerfCategory InCategory);

private:
	FSLTimingScope* Outer = nullptr;
	uint64 StartCycles = 0;

	/** Zeit der Messungen, die in dieser liegen. */
	uint64 InnerCycles = 0;
	ESLPerfCategory Category;
};

#if WITH_SL_DEBUG
#define SL_TIMING_SCOPE(CsvCategory, StatName, PerfCategory) \
	CSV_SCOPED_TIMING_STAT(CsvCategory, StatName); \
	const FSLTimingScope UE_JOIN(SLTimingScope_, __LINE__)(ESLPerfCategory::PerfCategory)
#else
#define SL_TIMING_SCOPE(CsvCategory, StatName, PerfCategory) CSV_SCOPED_TIMING_STAT(CsvCategory, StatName)
#endif
