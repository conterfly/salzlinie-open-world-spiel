// GPU-Messung für Modul 028. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.028.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLFxGpuCostTest, "SL.Render.028.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLFxGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 } };
	// Alles Durchsichtige zusammen, also samt Regen. Das ist mehr als die Partikel allein, deshalb nur als Warnung.
	// [PRÜFEN] Name der GPU-Spalte für durchsichtige Flächen in 5.9
	Plan.Budgets = { { TEXT("Translucency"), TEXT("Gewitter mit Partikeln bis ans Budget"), 0.40, false } };
	Plan.Commands = { TEXT("sl.Weather.Set Thunderstorm 0"), TEXT("sl.Fx.Fill 200") };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
