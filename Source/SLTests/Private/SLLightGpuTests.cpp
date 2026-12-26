// GPU-Messung für Modul 021. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.021.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLLightGpuCostTest, "SL.Render.021.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLLightGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 }, { TEXT("Mitternacht"), 0.0 } };
	Plan.Budgets = { { TEXT("Lumen"), TEXT("Lumen"), 3.60, true }, { TEXT("Shadow"), TEXT("Schatten"), 1.30, true } };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
