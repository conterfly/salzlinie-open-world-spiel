// Tests für Modul 008 (Automatische Tests). Start über Tools/Test.ps1 -Filter SL.Core.008
// Die Messroute läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Core.008.PerfRepeat -Game

#include "CoreMinimal.h"
#include "HAL/PlatformTime.h"
#include "Math/RandomStream.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Perf/SLPerfRoute.h"
#include "Perf/SLTimingScope.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "SLFlakyDetector.h"
#include "SLMeasure.h"
#include "SLMeasureFile.h"
#include "SLMeasureFlight.h"
#include "SLMeasureLog.h"
#include "SLPerfGateFiles.h"
#include "SLProfileCsv.h"
#include "SLPythonTool.h"
#include "SLTestConditions.h"
#include "SLTestGame.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace SLAutomationTests
{
	const TCHAR* const Folder = TEXT("008_Automatische-Tests");

#if CSV_PROFILER
	/** Nimmt 60 Bilder mit fester Last in der Kategorie KI auf und lässt Tools/PerfGate.py darüber urteilen. */
	class FLoadRun
	{
	public:
		FLoadRun(FAutomationTestBase& InTest, const TCHAR* Name, double InLoadMs, bool bInExpectRed)
			: Test(InTest)
			, Files(FSLMeasureFile::GetFolder(Folder) / Name)
			, LoadMs(InLoadMs)
			, bExpectRed(bInExpectRed)
		{
		}

		/** Einmal je Bild aufrufen. true, wenn das Urteil da ist. */
		bool Update()
		{
			if (FrameCount == 0)
			{
				if (!Test.TestFalse(TEXT("Es laeuft keine andere Aufnahme"), FCsvProfiler::IsCapturing()))
				{
					return true;
				}
				FCsvProfiler::Get()->BeginCapture();
			}
			if (FrameCount < MeasuredFrameCount)
			{
				++FrameCount;
				const FSLTimingScope Scope(ESLPerfCategory::Ai);
				const double EndSec = FPlatformTime::Seconds() + LoadMs / 1000.0;
				while (FPlatformTime::Seconds() < EndSec)
				{
				}
				return false;
			}
			if (FrameCount == MeasuredFrameCount)
			{
				++FrameCount;
				File = FCsvProfiler::Get()->EndCapture();
				WaitStartSec = FPlatformTime::Seconds();
			}
			if (!File.IsReady())
			{
				constexpr double ProfileTimeoutSec = 30.0;
				if (FPlatformTime::Seconds() - WaitStartSec < ProfileTimeoutSec)
				{
					return false;
				}
				Test.AddError(TEXT("Der CSV Profiler schreibt seine Datei nicht"));
				return true;
			}
			Judge();
			return true;
		}

	private:
		void Judge()
		{
			if (!Test.TestTrue(TEXT("Dateien fuer PerfGate.py geschrieben"), Files.IsReady() && Files.AddRun(File.Get())))
			{
				return;
			}
			FString Output;
			const int32 ExitCode = FSLPythonTool::Run(TEXT("PerfGate.py"), FString::Printf(TEXT("\"%s\""), *FPaths::ConvertRelativePathToFull(Files.GetFolder())), Output);
			Test.AddInfo(Output);

			TArray<FString> Lines;
			Output.ParseIntoArrayLines(Lines);
			const FString* const Row = Lines.FindByPredicate([](const FString& Line) { return Line.Contains(TEXT("CPU   KI ")); });
			if (!Test.TestNotNull(TEXT("PerfGate.py nennt die Kategorie KI"), Row))
			{
				return;
			}
			Test.TestEqual(FString::Printf(TEXT("%.1f ms Last in KI ist zu viel"), LoadMs), Row->StartsWith(TEXT("ROT")), bExpectRed);
			if (bExpectRed)
			{
				Test.TestEqual(TEXT("Exitcode sperrt den Merge"), ExitCode, 1);
				Test.TestTrue(TEXT("Die Schlusszeile nennt KI"), Lines.Last().Contains(TEXT("KI")));
			}
		}

		static constexpr int32 MeasuredFrameCount = 60;

		FAutomationTestBase& Test;

		/** Sein Debug-Subsystem schreibt die Budgetspalten in die Aufnahme. */
		FSLTestGame Game;
		FSLPerfGateFiles Files;
		TSharedFuture<FString> File;
		double LoadMs = 0.0;
		double WaitStartSec = 0.0;
		int32 FrameCount = 0;
		bool bExpectRed = false;
	};
#endif
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLMeasureStatsTest, "SL.Core.008.MeasureStats",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLMeasureStatsTest::RunTest(const FString& Parameters)
{
	// Von Hand gerechnet: Summe 55, Quadratabstände 82,5, geteilt durch 9 und daraus die Wurzel.
	constexpr double MeanGoal = 5.5;
	constexpr double DeviationGoal = 3.0276503541;
	constexpr double MaxError01 = 0.001;
	const TArray<double> Values = { 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0 };
	const FSLMeasure Known = FSLMeasure::Summarize(Values);
	FSLMeasureLog Log(*this, SLAutomationTests::Folder, TEXT("MeasureStats"));
	Log.AddTarget(TEXT("Mittel"), Known.Mean, TEXT("-"), MeanGoal, MaxError01);
	Log.AddTarget(TEXT("Abweichung"), Known.Deviation, TEXT("-"), DeviationGoal, MaxError01);
	Log.AddTarget(TEXT("Abweichung"), Known.GetDeviationPct(), TEXT("%"), 100.0 * DeviationGoal / MeanGoal, MaxError01);
	Log.AddTarget(TEXT("Streuung"), Known.GetSpreadPct(), TEXT("%"), 100.0 * 9.0 / MeanGoal, MaxError01);
	TestEqual(TEXT("Kleinster Wert"), Known.Min, 1.0);
	TestEqual(TEXT("Groesster Wert"), Known.Max, 10.0);

	const FSLMeasure Empty = FSLMeasure::Summarize({});
	TestEqual(TEXT("Leere Reihe"), Empty.RunCount, 0);
	TestEqual(TEXT("Leere Reihe ohne Abweichung"), Empty.GetDeviationPct(), 0.0);

	// Der erste Aufruf wärmt nur auf. Ein Ausreißer dort darf das Ergebnis nicht verfälschen.
	int32 CallCount = 0;
	const FSLMeasure Repeated = FSLMeasure::Repeat([&CallCount]() { return ++CallCount == 1 ? 1000.0 : 2.0; });
	TestEqual(TEXT("Aufrufe"), CallCount, FSLMeasure::DefaultRunCount + 1);
	TestEqual(TEXT("Mittel ohne den ersten Aufruf"), Repeated.Mean, 2.0);

	// Fester Zufallswert: Jeder Test beginnt mit derselben Reihe.
	FSLTestConditions::SeedRandom();
	const float First = FMath::FRand();
	FSLTestConditions::SeedRandom();
	TestEqual(TEXT("Gleiche Zufallsreihe"), FMath::FRand(), First);
	return true;
}

#if CSV_PROFILER

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLPerfGateFailTest, "SL.Core.008.PerfGateFail",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLPerfGateFailTest::RunTest(const FString& Parameters)
{
	using namespace SLAutomationTests;
	// Knapp unter dem Budget von 3 ms, dann mit 3 ms zusätzlicher Last. Ab 3,3 ms sperrt die Grenze.
	constexpr double NormalMs = 2.5;
	constexpr double ExtraMs = 3.0;
	const TSharedRef<TUniquePtr<FLoadRun>> Active = MakeShared<TUniquePtr<FLoadRun>>();
	const auto AddRun = [this, Active](const TCHAR* Name, double LoadMs, bool bExpectRed)
	{
		ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Active, Name, LoadMs, bExpectRed]()
		{
			if (!Active->IsValid())
			{
				*Active = MakeUnique<FLoadRun>(*this, Name, LoadMs, bExpectRed);
			}
			if (!(*Active)->Update())
			{
				return false;
			}
			Active->Reset();
			return true;
		}));
	};
	AddRun(TEXT("PerfGate_ohne_Last"), NormalMs, false);
	AddRun(TEXT("PerfGate_mit_Last"), NormalMs + ExtraMs, true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLPerfRepeatTest, "SL.Core.008.PerfRepeat",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLPerfRepeatTest::RunTest(const FString& Parameters)
{
	struct FState
	{
		FSLPerfGateFiles Files{ FSLMeasureFile::GetFolder(SLAutomationTests::Folder) / TEXT("Route") };
		TArray<double> FrameMs;
		TUniquePtr<FSLMeasureFlight> Flight;
	};
	const TSharedRef<FState> State = MakeShared<FState>();
	FSLMeasureFlight::FPlan Plan;
	// State gehört dem Befehl weiter unten, deshalb genügt hier die Adresse.
	Plan.OnRun = [this, RawState = &State.Get()](const FString& FileName, const TArray<FString>& Lines)
	{
		double MeanMs = 0.0;
		if (TestTrue(TEXT("Bildzeit im Profil"), FSLProfileCsv::ReadColumn(Lines, TEXT("FrameTime"), MeanMs)))
		{
			RawState->FrameMs.Add(MeanMs);
		}
		TestTrue(TEXT("Profil kopiert"), RawState->Files.IsReady() && RawState->Files.AddRun(FileName));
	};
	State->Flight = MakeUnique<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, State]()
	{
		if (!State->Flight->Update())
		{
			return false;
		}
		const USLPerfRoute* const Route = USLPerfRoute::Load();
		if (HasAnyErrors() || Route == nullptr)
		{
			return true;
		}
		const FSLMeasure Runs = FSLMeasure::Summarize(State->FrameMs);
		FSLMeasureLog Log(*this, SLAutomationTests::Folder, TEXT("PerfRepeat"));
		for (int32 Index = 0; Index < State->FrameMs.Num(); ++Index)
		{
			// Ob die Bildzeit reicht, entscheidet Tools/PerfGate.py mit diesen Dateien.
			Log.AddRange(FString::Printf(TEXT("Bildzeit Lauf %d"), Index + 1), State->FrameMs[Index], TEXT("ms"), 0.0, 1000.0);
		}
		Log.AddRange(TEXT("Streuung"), Runs.GetSpreadPct(), TEXT("%"), 0.0, Route->MaxSpreadPct);
		TestEqual(TEXT("Laeufe"), Runs.RunCount, Route->RunCount);
		return true;
	}));
	return true;
}

#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFlakyDetectorTest, "SL.Core.008.FlakyDetector",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLFlakyDetectorTest::RunTest(const FString& Parameters)
{
	const auto Repeat = [](double Failure01)
	{
		FRandomStream Random(FSLTestConditions::RandomSeed);
		FSLFlakyDetector Detector;
		for (int32 Run = 0; Run < FSLFlakyDetector::DefaultRunCount; ++Run)
		{
			const bool bGood = Random.FRand() >= Failure01;
			Detector.AddRun(bGood, FString::Printf(TEXT("Lauf %d"), Run));
		}
		return Detector;
	};
	const FSLFlakyDetector Flaky = Repeat(0.2);
	AddInfo(FString::Printf(TEXT("20 %% Zufallsfehler: %d von %d rot, Urteil %s"), Flaky.GetFailureCount(), Flaky.GetRunCount(), Flaky.GetVerdictName()));
	TestTrue(TEXT("Test mit 20 % Zufallsfehler wackelt"), Flaky.GetVerdict() == FSLFlakyDetector::EVerdict::Flaky);
	TestTrue(TEXT("Erste Meldung bleibt erhalten"), Flaky.GetMessage().StartsWith(TEXT("Lauf ")));
	TestTrue(TEXT("Fehlerfreier Test ist stabil"), Repeat(0.0).GetVerdict() == FSLFlakyDetector::EVerdict::Stable);
	TestTrue(TEXT("Immer roter Test wackelt nicht, er ist kaputt"), Repeat(1.1).GetVerdict() == FSLFlakyDetector::EVerdict::Broken);

	// Ein einziger roter Lauf von 50 sind 2 %, erlaubt ist weniger als 1 %.
	FSLFlakyDetector OneFailure;
	for (int32 Run = 0; Run < FSLFlakyDetector::DefaultRunCount; ++Run)
	{
		OneFailure.AddRun(Run != 7, FString());
	}
	TestTrue(TEXT("Schon ein roter Lauf faellt auf"), OneFailure.GetVerdict() == FSLFlakyDetector::EVerdict::Flaky);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLReportFileTest, "SL.Core.008.ReportFile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLReportFileTest::RunTest(const FString& Parameters)
{
	constexpr double MaxReportSec = 60.0;
	const FString Folder = FPaths::ConvertRelativePathToFull(FSLMeasureFile::GetFolder(SLAutomationTests::Folder) / TEXT("Bericht"));

	// So sieht index.json der Engine nach einem Lauf mit einem guten und einem roten Test aus.
	const FString Index = TEXT("{ \"tests\": [")
		TEXT("{ \"fullTestPath\": \"SL.Core.999.Gut\", \"state\": \"Success\", \"duration\": 0.5, \"entries\": [] },")
		TEXT("{ \"fullTestPath\": \"SL.Core.999.Kaputt\", \"state\": \"Fail\", \"duration\": 1.25, \"entries\": [")
		TEXT("{ \"event\": { \"type\": \"Error\", \"message\": \"Wert 3 statt 4 <x> & y\" } },")
		TEXT("{ \"event\": { \"type\": \"Info\", \"message\": \"Karte: L_Test_999\" } } ] } ] }");
	if (!TestTrue(TEXT("index.json geschrieben"), FFileHelper::SaveStringToFile(Index, *(Folder / TEXT("index.json")), FFileHelper::EEncodingOptions::ForceUTF8)))
	{
		return false;
	}

	const double StartSec = FPlatformTime::Seconds();
	FString Output;
	const int32 ExitCode = FSLPythonTool::Run(TEXT("TestReport.py"), FString::Printf(TEXT("\"%s\""), *Folder), Output);
	const double UsedSec = FPlatformTime::Seconds() - StartSec;
	AddInfo(Output);
	TestEqual(TEXT("Ein roter Test macht den Lauf rot"), ExitCode, 1);
	FSLMeasureLog Log(*this, SLAutomationTests::Folder, TEXT("ReportFile"));
	Log.AddRange(TEXT("Dauer des Berichts"), UsedSec, TEXT("s"), 0.0, MaxReportSec);

	FString Junit;
	FString Html;
	if (!TestTrue(TEXT("junit.xml"), FFileHelper::LoadFileToString(Junit, *(Folder / TEXT("junit.xml"))))
		|| !TestTrue(TEXT("Bericht.html"), FFileHelper::LoadFileToString(Html, *(Folder / TEXT("Bericht.html")))))
	{
		return false;
	}
	TestTrue(TEXT("JUnit nennt die Anzahl"), Junit.Contains(TEXT("tests=\"2\" failures=\"1\"")));
	TestTrue(TEXT("JUnit nennt den Test"), Junit.Contains(TEXT("classname=\"SL.Core.999\" name=\"Kaputt\"")));
	TestTrue(TEXT("JUnit nennt die Karte"), Junit.Contains(TEXT("name=\"Karte\" value=\"L_Test_999\"")));
	TestTrue(TEXT("JUnit nennt die Meldung"), Junit.Contains(TEXT("<failure message=\"Wert 3 statt 4 &lt;x&gt; &amp; y\"")));
	TestTrue(TEXT("HTML nennt Test und Meldung"), Html.Contains(TEXT("SL.Core.999.Kaputt")) && Html.Contains(TEXT("Wert 3 statt 4 &lt;x&gt; &amp; y")));
	return true;
}

#endif
