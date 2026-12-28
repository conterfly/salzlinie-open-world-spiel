// Fährt eine Kamera durch die Teststrecke L_Test_010 und zählt fehlende Zellen, Stopps und Speicher. Nur im Spiel: Tools/Test.ps1 -Game

#pragma once

#include "CoreMinimal.h"
#include "ProfilingDebugging/CsvProfiler.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Async/Future.h"
#include "Templates/Function.h"

class ACameraActor;
class FAutomationTestBase;
class USLStreamingSubsystem;
class UWorld;

class FSLStreamingDrive
{
public:
	struct FResult
	{
		int32 FrameCount = 0;

		/** Bilder, in denen im Umkreis von 400 m mindestens eine Zelle fehlte. */
		int32 MissingFrameCount = 0;
		int32 MaxMissingCells = 0;

		/** Bilder, die über 5 ms länger dauerten als das gleitende Mittel. */
		int32 StopCount = 0;
		double LongestStopMs = 0.0;

		/** Zeit des Nachladens je Bild auf dem Game Thread. */
		double StreamingMs = 0.0;

		/** Am Anfang, am Ende und im schlechtesten Fall, jeweils der ganze Prozess. */
		double StartMB = 0.0;
		double EndMB = 0.0;
		double MaxMB = 0.0;

		/** Speicher ohne eine einzige Zelle. Nur mit FPlan::bMeasureEmpty. */
		double EmptyMB = 0.0;

		/** Speicher der Grafikkarte im schlechtesten Fall, ohne das, was sie schon am leeren Ort belegt. */
		double MaxVideoMB = 0.0;
	};

	struct FPlan
	{
		double DurationSec = 0.0;

		/** Ort der Kamera nach so vielen Sekunden. */
		TFunction<FVector(double)> GetLocation;

		/** Misst vor der Fahrt den Speicher an einem Ort ohne Zellen. */
		bool bMeasureEmpty = false;

		/** Einmal je Bild während der Fahrt. */
		TFunction<void(UWorld&)> OnFrame;

		/** Nach der Fahrt, nur wenn sie vollständig war. */
		TFunction<void(const FResult&)> OnFinished;
	};

	FSLStreamingDrive(FAutomationTestBase& InTest, FPlan InPlan);

	/** Einmal je Bild aufrufen. true, wenn die Fahrt fertig oder abgebrochen ist. */
	bool Update();

	/** Welt des laufenden Spiels, sonst nullptr. */
	static UWorld* FindGameWorld();

	/** Speicher des ganzen Prozesses. */
	static double GetProcessMB();

private:
	enum class EPhase : uint8
	{
		OpenMap,
		Empty,
		Load,
		Drive,
		Return,
		ReadFile
	};

	/** false mit Testfehler, wenn die Karte fehlt oder nicht nachlädt. */
	bool OpenMap();
	bool Begin();
	void SetPhase(EPhase NewPhase, double Now);
	void MoveCamera(const FVector& Location) const;

	/** Alle Zellen am Ort der Kamera da und nichts mehr in Arbeit. */
	bool IsSettled(double Now) const;
	void Sample(double Now);
	bool Finish();

	FAutomationTestBase& Test;
	FPlan Plan;
	FResult Result;
	TWeakObjectPtr<UWorld> World;
	TWeakObjectPtr<USLStreamingSubsystem> Streaming;
	TWeakObjectPtr<ACameraActor> Camera;
	TSharedFuture<FString> File;
	EPhase Phase = EPhase::OpenMap;
	double PhaseStart = 0.0;
	double LastFrameSec = 0.0;
	double EmptyVideoMB = 0.0;

	/** Gleitendes Mittel der Bildzeit. */
	double MeanFrameMs = 0.0;
	bool bOpened = false;
};

#endif
