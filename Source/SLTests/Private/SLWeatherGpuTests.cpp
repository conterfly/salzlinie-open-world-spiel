// GPU-Messung für Modul 023. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.023.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLWeatherGpuCostTest, "SL.Render.023.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLWeatherGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 }, { TEXT("Mitternacht"), 0.0 } };
	// VolumetricFog, dazu ExponentialHeightFog (der fällt auch ohne Wetter an). Die Tropfen stecken in Translucency, zusammen mit Glas und Wasser.
	Plan.Budgets = { { TEXT("Fog"), TEXT("Nebel"), 0.30, true }, { TEXT("Translucency"), TEXT("Regen und alles Durchsichtige"), 0.30, false } };
	Plan.Weather = ESLWeather::Rain;
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
