// Leistungsmessung nach Master 5: Eine Kamera fliegt die Route DA_PerfRoute_M1, der CSV Profiler schreibt mit. Nur im Spiel: Tools/Test.ps1 -Game

#pragma once

#include "CoreMinimal.h"
#include "Misc/Optional.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "SLTypes.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Async/Future.h"
#include "Templates/Function.h"

class ACameraActor;
class ASLPerfRouteActor;
class FAutomationTestBase;
class USLPerfRoute;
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
		/** Leer = nur die Uhrzeit der Route. */
		TArray<FTimeOfDay> TimesOfDay;
		TArray<FBudget> Budgets;
		/** Zusätzliche Konsolenbefehle vor dem ersten Lauf. */
		TArray<const TCHAR*> Commands;
		/** Statt des Wetters der Route. */
		TOptional<ESLWeather> Weather;
		/** Einmal je Bild während eines gewerteten Laufs, mit der Zeit in Sekunden. */
		TFunction<void(double)> OnFrame;
		/** Nach jedem gewerteten Lauf mit der Datei des CSV Profilers und ihren Zeilen. */
		TFunction<void(const FString&, const TArray<FString>&)> OnRun;
	};

	FSLMeasureFlight(FAutomationTestBase& InTest, FPlan InPlan);

	/** Einmal je Bild aufrufen. true, wenn alles gemessen oder die Messung abgebrochen ist. */
	bool Update();

private:
	enum class EPhase : uint8
	{
		Start,
		/** Ein Umlauf ohne Wertung: Danach sind alle Shader und Texturen der Strecke fertig. */
		FirstLap,
		WarmUp,
		Fly,
		ReadFile
	};

	bool Start();
	void SetPhase(EPhase NewPhase, double Now);

	/** Stellt Uhrzeit, Wetter und Zufallswert für den nächsten Lauf. */
	void BeginWarmUp(double Now);
	void MoveCamera(double Share01) const;

	/** Wertet den Lauf aus und startet den nächsten. true nach dem letzten Lauf oder bei einem Fehler. */
	bool FinishRun(double Now);
	void ReportTimeOfDay(const TCHAR* Name);

	FAutomationTestBase& Test;
	FPlan Plan;
	TWeakObjectPtr<ASLPerfRouteActor> Path;
	/** Path hält das Asset im Speicher. */
	TWeakObjectPtr<USLPerfRoute> Route;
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
