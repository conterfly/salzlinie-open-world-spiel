// Texturspeicher und Materialkosten für Modul 025. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.025.TexturePool -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "ContentStreaming.h"
#include "Misc/AutomationTest.h"

namespace SLMaterialGpuTests
{
	constexpr double BytesPerMB = 1024.0 * 1024.0;
	constexpr double MaxPoolMB = 2300.0;
	constexpr double MaxBlurSec = 0.5;
	constexpr double MaxMaterialMs = 1.20;

	/** Höchstwerte aus allen Bildern des Flugs. */
	struct FPoolStats
	{
		void Update(double Now)
		{
			// Zwischen zwei Läufen wartet der Messflug, diese Zeit zählt nicht als Unschärfe.
			constexpr double PauseSec = 5.0;
			if (Now - LastFrame > PauseSec)
			{
				BlurStart.Reset();
			}
			LastFrame = Now;

			const IRenderAssetStreamingManager& Manager = IStreamingManager::Get().GetRenderAssetStreamingManager();
			++FrameCount;
			PoolMB = Manager.GetPoolSize() / BytesPerMB;
			RequiredMB = FMath::Max(RequiredMB, Manager.GetRequiredPoolSize() / BytesPerMB);
			OverBudgetMB = FMath::Max(OverBudgetMB, Manager.GetMemoryOverBudget() / BytesPerMB);

			// [PRÜFEN] Zahl der Texturen, die feiner sein sollten, als sie gerade sind.
			if (Manager.GetNumWantingResources() == 0)
			{
				BlurStart.Reset();
				return;
			}
			if (!BlurStart.IsSet())
			{
				BlurStart = Now;
			}
			BlurSec = FMath::Max(BlurSec, Now - BlurStart.GetValue());
		}

		void Report(FAutomationTestBase& Test) const
		{
			if (FrameCount == 0)
			{
				return;
			}
			Test.AddInfo(FString::Printf(TEXT("Pool %.0f MB, gebraucht %.0f MB, ueber Budget %.0f MB, laengste Unschaerfe %.2f s in %d Bildern"),
				PoolMB, RequiredMB, OverBudgetMB, BlurSec, FrameCount));
			Test.TestTrue(TEXT("Der Pool ist hoechstens 2.300 MB gross"), PoolMB > 0.0 && PoolMB <= MaxPoolMB);
			Test.TestTrue(TEXT("Die Karte braucht hoechstens 2.300 MB"), RequiredMB > 0.0 && RequiredMB <= MaxPoolMB);
			Test.TestTrue(TEXT("Nie ueber Budget"), OverBudgetMB <= 0.0);
			Test.TestTrue(TEXT("Keine Textur laenger als 0,5 s unscharf"), BlurSec <= MaxBlurSec);
		}

		int32 FrameCount = 0;
		double PoolMB = 0.0;
		double RequiredMB = 0.0;
		double OverBudgetMB = 0.0;
		double BlurSec = 0.0;
		double LastFrame = 0.0;
		TOptional<double> BlurStart;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLTexturePoolTest, "SL.Render.025.TexturePool",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLTexturePoolTest::RunTest(const FString& Parameters)
{
	using namespace SLMaterialGpuTests;

	const TSharedRef<FPoolStats> Stats = MakeShared<FPoolStats>();
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 } };
	// [PRÜFEN] Namen der GPU-Spalten für Materialien in 5.9, deshalb nur als Warnung.
	Plan.Budgets = { { TEXT("BasePass"), TEXT("Materialien"), MaxMaterialMs, false } };
	Plan.Commands = { TEXT("sg.TextureQuality 2") };
	Plan.OnFrame = [Stats](double Now) { Stats->Update(Now); };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([this, Flight, Stats]()
	{
		const bool bDone = Flight->Update();
		if (bDone)
		{
			Stats->Report(*this);
		}
		return bDone;
	}));
	return true;
}

#endif
