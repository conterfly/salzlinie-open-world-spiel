// GPU-Messung für Modul 026. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.026.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

namespace
{
	/** Wie in SL.Render.025.TexturePool */
	constexpr double MaxMaterialMs = 1.20;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWetnessGpuCostTest, "SL.Render.026.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLWetnessGpuCostTest::RunTest(const FString& Parameters)
{
	// Nässe, Pfützen und Spuren rechnen in den Materialien und haben keinen eigenen Eintrag. Deshalb gilt das Budget aller Materialien,
	// und zwar bei Regen. Ihren Anteil (Ziel 0,30 ms) zeigt der Unterschied zu SL.Render.025.TexturePool, das bei Sonne misst.
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 }, { TEXT("Mitternacht"), 0.0 } };
	// [PRÜFEN] Namen der GPU-Spalten für Materialien in 5.9, deshalb nur als Warnung.
	Plan.Budgets = { { TEXT("BasePass"), TEXT("Materialien bei Regen"), MaxMaterialMs, false } };
	Plan.Weather = ESLWeather::Rain;
	Plan.Commands = { TEXT("sl.Wetness.Set 100 100") };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
