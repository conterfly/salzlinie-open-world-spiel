// GPU-Messung für Modul 042. Läuft nur im Spiel: Tools/Test.ps1 -Filter SL.Vehicle.042.LodCost -Game

#include "SLMeasureFlight.h"

#if WITH_DEV_AUTOMATION_TESTS && CSV_PROFILER

#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarLodCostTest, "SL.Vehicle.042.LodCost",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::NonNullRHI | EAutomationTestFlags::ProductFilter)

bool FSLCarLodCostTest::RunTest(const FString& Parameters)
{
	FSLMeasureFlight::FPlan Plan;
	// Die Spalte enthält auch Häuser und Boden. Allein für die Autos gilt das Budget, deshalb nur als Warnung.
	Plan.Budgets = { { TEXT("Nanite"), TEXT("80 Autos samt Umgebung"), 0.30, false } };
	Plan.Commands = { TEXT("sl.Car.All 8") };
	const TSharedRef<FSLMeasureFlight> Flight = MakeShared<FSLMeasureFlight>(*this, MoveTemp(Plan));
	ADD_LATENT_AUTOMATION_COMMAND(FFunctionLatentCommand([Flight]() { return Flight->Update(); }));
	return true;
}

#endif
