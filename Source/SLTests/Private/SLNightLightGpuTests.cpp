// GPU-Messung für Modul 027. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.027.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLNightLightGpuCostTest, "SL.Render.027.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLNightLightGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mitternacht"), 0.0 } };
	// [PRÜFEN] Name der GPU-Spalte für MegaLights in 5.9, deshalb nur als Warnung.
	Plan.Budgets = { { TEXT("MegaLights"), TEXT("1000 Lampen mit Schatten"), 0.70, false } };
	Plan.Commands = { TEXT("sl.Light.Fill 1000") };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
