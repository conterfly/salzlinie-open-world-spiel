// Bildrate und dynamische Auflösung für Modul 030. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.030.TargetFps -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "DynamicResolutionState.h"
#include "DynamicRHI.h"
#include "Engine/Engine.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "SLBenchmark.h"
#include "SLMeasureLog.h"

namespace SLGraphicsGpuTests
{
	const TCHAR* const MeasureFolder = TEXT("030_Grafikeinstellungen");

	/** Zeiten aller Bilder eines Laufs. */
	struct FFrames
	{
		double LastSec = 0.0;
		TArray<double> TimesMs;
	};

	/**
	 * Misst, wie schnell die Auflösung sinkt, wenn die Grafikkarte 5 ms zu lange braucht.
	 * Statt die Last zu erhöhen, senkt der Test das Zeitziel um 5 ms. Für die Regelung ist das dasselbe, aber auf jeder Karte gleich genau.
	 */
	class FReactRun
	{
	public:
		explicit FReactRun(FAutomationTestBase& InTest)
			: Test(InTest)
		{
		}

		/** Einmal je Bild aufrufen. true, wenn alles gemessen oder abgebrochen ist. */
		bool Update()
		{
			constexpr double MeasureSec = 5.0;
			constexpr double SettleSec = 3.0;
			constexpr double GiveUpSec = 2.0;
			constexpr double ExtraMs = 5.0;
			constexpr double LeastTargetMs = 1.0;
			constexpr float LeastDrop01 = 0.02f;

			const double Now = FPlatformTime::Seconds();
			switch (Phase)
			{
			case 0:
				if (GDynamicRHI == nullptr)
				{
					Test.AddError(TEXT("Ohne Grafikkarte gibt es keine Zeiten"));
					return true;
				}
				GEngine->SetDynamicResolutionUserSetting(true);
				for (const TCHAR* const Command : { TEXT("r.DynamicRes.OperationMode 2"), TEXT("r.DynamicRes.MinScreenPercentage 40"), TEXT("r.DynamicRes.MaxScreenPercentage 66.7"),
					TEXT("r.DynamicRes.TargetedGPUHeadRoomPercentage 0"), TEXT("t.MaxFPS 0"), TEXT("r.VSync 0") })
				{
					GEngine->Exec(nullptr, Command);
				}
				SetBudget(1000.0);
				Next(Now);
				return false;

			case 1:
				SumMs += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
				++FrameCount;
				if (Now - PhaseStart < MeasureSec)
				{
					return false;
				}
				NormalMs = SumMs / FrameCount;
				Test.AddInfo(FString::Printf(TEXT("Grafikkarte braucht %.1f ms"), NormalMs));
				if (NormalMs - ExtraMs < LeastTargetMs)
				{
					Test.AddWarning(TEXT("Die Karte ist hier zu schnell fuer diese Messung. Bild groesser stellen oder mit sl.Graphics.Preset Ultra wiederholen"));
					return true;
				}
				// Etwas Luft, damit normales Schwanken noch nichts auslöst.
				SetBudget(NormalMs * 1.15);
				Next(Now);
				return false;

			case 2:
				if (Now - PhaseStart >= SettleSec)
				{
					StartFraction = GetFraction();
					SetBudget(NormalMs - ExtraMs);
					Next(Now);
				}
				return false;

			default:
				if (GetFraction() > StartFraction * (1.0f - LeastDrop01) && Now - PhaseStart < GiveUpSec)
				{
					return false;
				}
				FSLMeasureLog(Test, MeasureFolder, TEXT("DynResReact")).AddRange(TEXT("Zeit bis zur kleineren Aufloesung"), Now - PhaseStart, TEXT("s"), 0.0, 0.25);
				GEngine->Exec(nullptr, TEXT("r.DynamicRes.OperationMode 0"));
				return true;
			}
		}

	private:
		void Next(double Now)
		{
			++Phase;
			PhaseStart = Now;
		}

		static void SetBudget(double Ms)
		{
			GEngine->Exec(nullptr, *FString::Printf(TEXT("r.DynamicRes.FrameTimeBudget %.2f"), Ms));
		}

		static float GetFraction()
		{
			FDynamicResolutionStateInfos Infos;
			GEngine->GetDynamicResolutionCurrentStateInfos(Infos);
			return Infos.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction];
		}

		FAutomationTestBase& Test;
		int32 Phase = 0;
		int32 FrameCount = 0;
		double PhaseStart = 0.0;
		double SumMs = 0.0;
		double NormalMs = 0.0;
		float StartFraction = 1.0f;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsTargetFpsTest, "SL.Render.030.TargetFps",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsTargetFpsTest::RunTest(const FString& Parameters)
{
	using namespace SLGraphicsGpuTests;
	constexpr double MaxMeanMs = 16.6;
	constexpr double MaxPercentileMs = 20.0;
	constexpr double MaxPauseMs = 1000.0;

	const TSharedRef<FFrames> Frames = MakeShared<FFrames>();
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 } };
	// [PRÜFEN] Name der GPU-Spalte für TSR, Nachbearbeitung und Hochrechnen in 5.9
	Plan.Budgets = { { TEXT("Postprocessing"), TEXT("TSR und Nachbearbeitung"), 1.70, false } };
	Plan.OnFrame = [Frames](double Now)
	{
		const double TimeMs = (Now - Frames->LastSec) * 1000.0;
		Frames->LastSec = Now;
		if (TimeMs < MaxPauseMs)
		{
			// Die Pause vor dem ersten Bild eines Laufs zählt nicht.
			Frames->TimesMs.Add(TimeMs);
		}
	};
	Plan.OnRun = [this, Frames](const FString&, const TArray<FString>&)
	{
		double SumMs = 0.0;
		for (const double TimeMs : Frames->TimesMs)
		{
			SumMs += TimeMs;
		}
		FSLMeasureLog Log(*this, MeasureFolder, TEXT("TargetFps"));
		Log.AddRange(TEXT("Mittlere Bildzeit auf Hoch"), SumMs / FMath::Max(Frames->TimesMs.Num(), 1), TEXT("ms"), 0.1, MaxMeanMs);
		Log.AddRange(TEXT("99 von 100 Bildern"), USLBenchmark::GetPercentileMs(Frames->TimesMs), TEXT("ms"), 0.1, MaxPercentileMs);
		Frames->TimesMs.Reset();
		Frames->LastSec = 0.0;
	};
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLGraphicsDynResReactTest, "SL.Render.030.DynResReact",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLGraphicsDynResReactTest::RunTest(const FString& Parameters)
{
	const TSharedRef<SLGraphicsGpuTests::FReactRun> Run = MakeShared<SLGraphicsGpuTests::FReactRun>(*this);
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Run]() { return Run->Update(); }));
	return true;
}

#endif
