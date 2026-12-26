// Messung nach Master 5: Kamera fliegt 60 s um den Block, der CSV Profiler schreibt mit. Nur im Spiel: Tools/Test.ps1 -Game

#pragma once

#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Async/Future.h"
#include "Templates/Function.h"

class ACameraActor;
class FAutomationTestBase;
class USLWorldClockSubsystem;

class FSLMeasureFlight
{
public:
	struct FTimeOfDay
	{
		const TCHAR* Name;
		double Hour;
	};

	/** Summe aller GPU-Spalten, deren Name Column enthält. */
	struct FBudget
	{
		const TCHAR* Column;
		const TCHAR* Label;
		double MaxMs;
		/** false = nur Warnung, wenn es teurer ist oder die Spalte fehlt. */
		bool bRequired;
	};

	struct FPlan
	{
		TArray<FTimeOfDay> TimesOfDay;
		TArray<FBudget> Budgets;
		/** Zusätzliche Konsolenbefehle vor dem ersten Lauf. */
		TArray<const TCHAR*> Commands;
		/** Einmal je Bild während des Flugs, mit der Zeit in Sekunden. */
		TFunction<void(double)> OnFrame;
	};

	FSLMeasureFlight(FAutomationTestBase& InTest, FPlan InPlan);

	/** Einmal je Bild aufrufen. true, wenn alles gemessen oder die Messung abgebrochen ist. */
	bool Update();

private:
	enum class EPhase : uint8
	{
		Start,
		WarmUp,
		Fly,
		ReadFile
	};

	bool Start();
	void BeginWarmUp(double Now);
	void MoveCamera(double Share01) const;

	/** Wertet den Lauf aus und startet den nächsten. true nach dem letzten Lauf oder bei einem Fehler. */
	bool FinishRun(double Now);
	void ReportTimeOfDay(const TCHAR* Name);

	FAutomationTestBase& Test;
	const FPlan Plan;
	TWeakObjectPtr<USLWorldClockSubsystem> Clock;
	TWeakObjectPtr<ACameraActor> Camera;
	TSharedFuture<FString> File;
	EPhase Phase = EPhase::Start;
	double PhaseStart = 0.0;
	int32 Run = 0;
	/** Je Budget die Summe der Läufe einer Tageszeit. */
	TArray<double> SumsMs;
};

#endif
