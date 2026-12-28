// GPU-Messung für Modul 022. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Render.022.GpuCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLSkyGpuCostTest, "SL.Render.022.GpuCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLSkyGpuCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	Plan.TimesOfDay = { { TEXT("Mittag"), 12.0 }, { TEXT("Mitternacht"), 0.0 } };
	// VolumetricCloud, VolumetricCloudShadow, VolCloudReconstruction und VolCloudComposeOverScene. SkyAtmosphere und CaptureConvolveSkyEnvMap
	Plan.Budgets = { { TEXT("Cloud"), TEXT("Wolken"), 0.80, true }, { TEXT("Sky"), TEXT("Himmelslicht"), 0.20, false } };
	Plan.Commands = { TEXT("sl.Sky.Coverage 100") };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
