// Tests für Modul 041 (Fahrphysik). Start über Tools/Test.ps1 -Filter SL.Vehicle.041
// Gefahren wird die Referenz-Limousine in einer kleinen Testwelt. Alle Messwerte landen in Saved/Messwerte/041_Fahrphysik.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/Actor.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "PhysicsEngine/PhysicsSettings.h"
#include "SLEventBus.h"
#include "SLGameplayTags.h"
#include "SLImpactFilter.h"
#include "SLMeasureLog.h"
#include "SLTestListener.h"
#include "SLTireCurve.h"
#include "SLTireModel.h"
#include "SLVehicle.h"
#include "SLVehicleMovement.h"
#include "SLVehiclePhys.h"
#include "SLVehicleTestRig.h"
#include "SLVehicleUnits.h"
#include "UObject/StrongObjectPtr.h"

namespace SLVehicleTests
{
	constexpr int32 RunCount = 10;
	const TCHAR* const Folder = TEXT("041_Fahrphysik");

	/** Asphalt bei 100 % Nässe. Diesen Reibwert liefert später Modul 026. */
	FSLSurfaceState MakeWetAsphalt()
	{
		FSLSurfaceState Surface;
		Surface.Friction = 0.69f;
		Surface.WetnessPct = 100.0f;
		return Surface;
	}

	/** Zehn Bremsungen aus 100 km/h, jede mit einem neuen Auto. */
	void MeasureBrakeRuns(FAutomationTestBase& Test, FSLMeasureLog& Log, const FSLSurfaceState* Surface, double TargetM)
	{
		constexpr double RoadM = 400.0;
		for (int32 Run = 1; Run <= RunCount; ++Run)
		{
			FSLVehicleTestRig Rig;
			Rig.AddRoad(RoadM);
			if (Surface != nullptr)
			{
				Rig.SetSurface(*Surface);
			}
			ASLVehicle* const Vehicle = Rig.SpawnVehicle(Test);
			if (Vehicle == nullptr)
			{
				return;
			}
			Log.AddTarget(FString::Printf(TEXT("Lauf %d: Bremsweg aus 100 km/h"), Run), Rig.MeasureBraking(*Vehicle, 100.0).DistanceM, TEXT("m"), TargetM);
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleAccelTest, "SL.Vehicle.041.Accel0To100",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleAccelTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;

	FSLMeasureLog Log(*this, Folder, TEXT("Accel0To100"));
	for (int32 Run = 1; Run <= RunCount; ++Run)
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(400.0);
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		Log.AddTarget(FString::Printf(TEXT("Lauf %d: 0 bis 100 km/h"), Run), Rig.MeasureAccelSec(*Vehicle, 100.0), TEXT("s"), 7.5);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleBrakeDryTest, "SL.Vehicle.041.BrakeDry",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleBrakeDryTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;

	FSLMeasureLog Log(*this, Folder, TEXT("BrakeDry"));
	MeasureBrakeRuns(*this, Log, nullptr, 38.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleBrakeWetTest, "SL.Vehicle.041.BrakeWet",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleBrakeWetTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;

	FSLMeasureLog Log(*this, Folder, TEXT("BrakeWet"));
	const FSLSurfaceState Wet = MakeWetAsphalt();
	MeasureBrakeRuns(*this, Log, &Wet, 55.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleSkidpadTest, "SL.Vehicle.041.Skidpad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleSkidpadTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr double RadiusM = 50.0;

	// Der Kreis liegt rechts vom Auto, die Fahrbahn reicht dort nur 100 m weit.
	const FVector StartM(0.0, -RadiusM, 0.0);

	FSLMeasureLog Log(*this, Folder, TEXT("Skidpad"));
	for (const bool bWet : { false, true })
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(200.0);
		if (bWet)
		{
			Rig.SetSurface(MakeWetAsphalt());
		}
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this, StartM);
		if (Vehicle == nullptr)
		{
			return false;
		}
		const FSLVehicleTestRig::FCornering Result = Rig.MeasureCornering(*Vehicle, RadiusM);
		Log.AddTarget(bWet ? TEXT("Kreis 50 m nass") : TEXT("Kreis 50 m trocken"), Result.MaxG, TEXT("g"), bWet ? 0.62 : 0.90);
		if (!bWet)
		{
			Log.AddRange(TEXT("Wanken bei 0,8 g"), Result.RollDeg, TEXT("Grad"), 3.0, 4.0);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleRestStabilityTest, "SL.Vehicle.041.RestStability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleRestStabilityTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr double SlopePct = 10.0;
	constexpr double StandSec = 60.0;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(50.0, SlopePct);
	const FRotator Rotation(FMath::RadiansToDegrees(FMath::Atan(SlopePct / 100.0)), 0.0, 0.0);
	ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this, FVector::ZeroVector, Rotation);
	if (Vehicle == nullptr)
	{
		return false;
	}
	FSLVehicleTestRig::Drive(*Vehicle, 0.0, 0.0, 0.0, 1.0);
	const FVector Start = Vehicle->GetActorLocation();
	double WayCm = 0.0;
	for (int32 Second = 0; Second < FMath::RoundToInt32(StandSec); ++Second)
	{
		Rig.Run(1.0);
		WayCm = FMath::Max(WayCm, FVector::Dist(Start, Vehicle->GetActorLocation()));
	}
	FSLMeasureLog Log(*this, Folder, TEXT("RestStability"));
	Log.AddRange(TEXT("Weg in 60 s auf 10 % Gefaelle mit Handbremse"), WayCm, TEXT("cm"), 0.0, 1.0);
	TestFalse(TEXT("Ein stehendes Auto kostet keine Physik"), Vehicle->GetWheeledMovement()->IsAwake());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleEightyCarsTest, "SL.Vehicle.041.EightyCars",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleEightyCarsTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr int32 CarCount = 80;
	constexpr int32 CarsPerRow = 16;
	constexpr double ColumnM = 4.0;
	constexpr double RowM = 12.0;
	constexpr double WarmupSec = 4.0;
	constexpr double MeasureSec = 5.0;
	constexpr double BudgetMs = 1.5;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(800.0);
	const double EmptyMs = Rig.MeasureFrameMs(MeasureSec);

	// Ohne Spieler gibt es keine Kamera, also rechnen alle Autos in voller Genauigkeit. Schlimmer kann es im Spiel nicht kommen.
	TArray<ASLVehicle*> Vehicles;
	for (int32 Index = 0; Index < CarCount; ++Index)
	{
		const FVector SpotM(Index / CarsPerRow * RowM, (Index % CarsPerRow - (CarsPerRow - 1) / 2.0) * ColumnM, 0.0);
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this, SpotM);
		if (Vehicle == nullptr)
		{
			return false;
		}
		Vehicles.Add(Vehicle);
	}
	for (const ASLVehicle* const Vehicle : Vehicles)
	{
		FSLVehicleTestRig::Drive(*Vehicle, 0.4);
	}
	Rig.Run(WarmupSec);
	const double FullMs = Rig.MeasureFrameMs(MeasureSec);

	FSLMeasureLog Log(*this, Folder, TEXT("EightyCars"));
	Log.AddRange(TEXT("80 fahrende Autos je Bild"), FullMs - EmptyMs, TEXT("ms"), 0.0, BudgetMs);
	for (const ASLVehicle* const Vehicle : Vehicles)
	{
		TestTrue(TEXT("Auto faehrt"), FSLVehicleTestRig::GetSpeedKmh(*Vehicle) > 20.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleLimitsTest, "SL.Vehicle.041.Limits",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleLimitsTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	FSLMeasureLog Log(*this, Folder, TEXT("Limits"));

	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(8000.0);
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		Log.AddTarget(TEXT("Spitze"), Rig.MeasureTopSpeedKmh(*Vehicle, 120.0), TEXT("km/h"), 210.0);
	}

	double BrakeM[2] = {};
	for (const bool bAbs : { false, true })
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(400.0);
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		Vehicle->GetWheeledMovement()->SetAbs(bAbs);
		const FSLVehicleTestRig::FBraking Braking = Rig.MeasureBraking(*Vehicle, 100.0);
		BrakeM[bAbs ? 1 : 0] = Braking.DistanceM;
		if (bAbs)
		{
			Log.AddRange(TEXT("Nicken beim Vollbremsen"), Braking.PitchDeg, TEXT("Grad"), 1.5, 2.5);
		}
	}
	Log.AddTarget(TEXT("Bremsweg ohne ABS im Verhaeltnis"), BrakeM[0] / BrakeM[1], TEXT("x"), 1.15);

	// Vollgas auf nassem Asphalt: Mit Traktionshilfe bleiben die Hinterräder am besten Schlupf (100 %), ohne drehen sie durch.
	for (const bool bTractionControl : { false, true })
	{
		constexpr double LaunchSec = 2.0;
		constexpr double SlipLimitPct = 110.0;
		constexpr double SpinLimitPct = 1000.0;
		FSLVehicleTestRig Rig;
		Rig.AddRoad(100.0);
		Rig.SetSurface(MakeWetAsphalt());
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		USLVehicleMovement& Movement = *Vehicle->GetWheeledMovement();
		Movement.SetTractionControl(bTractionControl);
		FSLVehicleTestRig::Drive(*Vehicle, 1.0);
		Rig.Run(LaunchSec);
		const double SlipPct = Movement.GetReadout().Wheels[2].Motion.SlipShare * 100.0;
		Log.AddRange(bTractionControl ? TEXT("Schlupf mit Traktionshilfe") : TEXT("Schlupf ohne Traktionshilfe"), SlipPct, TEXT("%"),
			bTractionControl ? 0.0 : SlipLimitPct, bTractionControl ? SlipLimitPct : SpinLimitPct);
	}

	// Diese Ziele stehen schon in den Kennwerten.
	const USLVehiclePhys& Phys = *GetDefault<USLVehiclePhys>();
	const FSLVehicleSpec Spec = FSLVehicleSpec::Make(Phys);
	for (const int32 Index : { 0, 2 })
	{
		const FSLWheelSpec& Wheel = Spec.Wheels[Index];
		const double FrequencyHz = FMath::Sqrt(Wheel.SpringNPerM * SLVehicleUnits::GravityMs2 / Wheel.StaticLoadN) / UE_DOUBLE_TWO_PI;
		Log.AddTarget(Index == 0 ? TEXT("Eigenfrequenz vorn") : TEXT("Eigenfrequenz hinten"), FrequencyHz, TEXT("Hz"), Index == 0 ? 1.3 : 1.5, 0.01);
		Log.AddTarget(Index == 0 ? TEXT("Federweg vorn") : TEXT("Federweg hinten"), (Wheel.BumpTravelM + Wheel.DroopTravelM) * SLVehicleUnits::CmPerM, TEXT("cm"), 18.0, 0.01);
	}
	Log.AddTarget(TEXT("Einschlag im Stand"), FMath::RadiansToDegrees(Spec.GetMaxSteerRad(0.0)), TEXT("Grad"), 35.0, 0.01);
	Log.AddTarget(TEXT("Einschlag bei 150 km/h"), FMath::RadiansToDegrees(Spec.GetMaxSteerRad(150.0 / SLVehicleUnits::KmhPerMs)), TEXT("Grad"), 8.0, 0.01);
	Log.AddTarget(TEXT("Lenkrad je Seite"), Phys.SteeringWheelDeg, TEXT("Grad"), 540.0, 0.01);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleFrameRatesTest, "SL.Vehicle.041.FrameRates",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleFrameRatesTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr double Rates[] = { 60.0, 30.0, 120.0 };
	constexpr double MaxDifference01 = 0.02;

	// Ohne Substepping wäre jeder Vergleich zufällig.
	const UPhysicsSettings& Settings = *UPhysicsSettings::Get();
	TestTrue(TEXT("Substepping ist an, siehe Config/DefaultEngine.ini"), Settings.bSubstepping);
	TestEqual(TEXT("Hoechstens vier Physik-Schritte je Bild"), Settings.MaxSubsteps, 4);

	FSLMeasureLog Log(*this, Folder, TEXT("FrameRates"));
	double AccelAt60 = 0.0;
	double BrakeAt60 = 0.0;
	for (const double Rate : Rates)
	{
		double AccelSec = 0.0;
		double BrakeM = 0.0;
		for (const bool bBrake : { false, true })
		{
			FSLVehicleTestRig Rig(Rate);
			Rig.AddRoad(400.0);
			ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
			if (Vehicle == nullptr)
			{
				return false;
			}
			if (bBrake)
			{
				BrakeM = Rig.MeasureBraking(*Vehicle, 100.0).DistanceM;
			}
			else
			{
				AccelSec = Rig.MeasureAccelSec(*Vehicle, 100.0);
			}
		}
		if (Rate == Rates[0])
		{
			AccelAt60 = AccelSec;
			BrakeAt60 = BrakeM;
		}
		Log.AddTarget(FString::Printf(TEXT("0 bis 100 km/h mit %.0f FPS"), Rate), AccelSec, TEXT("s"), AccelAt60, MaxDifference01);
		Log.AddTarget(FString::Printf(TEXT("Bremsweg mit %.0f FPS"), Rate), BrakeM, TEXT("m"), BrakeAt60, MaxDifference01);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleTireCurveTest, "SL.Vehicle.041.TireCurve",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleTireCurveTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr double LoadN = 3700.0;
	const FSLTireSpec Spec = USLTireModel::MakeSpec(*GetDefault<USLTireCurve>());
	FSLMeasureLog Log(*this, Folder, TEXT("TireCurve"));

	// Die größte Kraft suchen, ohne die Kennwerte zu benutzen.
	const auto FindPeak = [&Spec](auto MakeSlip, double Step, double End, double& OutForceN)
	{
		double Best = 0.0;
		OutForceN = 0.0;
		for (double Value = Step; Value <= End; Value += Step)
		{
			const double ForceN = USLTireModel::GetForceN(MakeSlip(Value), LoadN, 1.0, Spec).Size();
			if (ForceN > OutForceN)
			{
				OutForceN = ForceN;
				Best = Value;
			}
		}
		return Best;
	};
	const auto Along = [](double Pct) { return FVector2D(Pct / 100.0, 0.0); };
	const auto Across = [](double Deg) { return FVector2D(0.0, FMath::Tan(FMath::DegreesToRadians(Deg))); };

	double PeakN = 0.0;
	Log.AddTarget(TEXT("Bester Schlupf"), FindPeak(Along, 0.1, 100.0, PeakN), TEXT("%"), 10.0, 0.02);
	Log.AddTarget(TEXT("Kraft beim Rutschen"), USLTireModel::GetForceN(Along(100.0), LoadN, 1.0, Spec).Size() / PeakN, TEXT("x"), 0.75, 0.01);
	Log.AddTarget(TEXT("Bester Schraeglauf"), FindPeak(Across, 0.1, 60.0, PeakN), TEXT("Grad"), 8.0, 0.02);
	Log.AddTarget(TEXT("Seitenkraft beim Rutschen"), USLTireModel::GetForceN(Across(60.0), LoadN, 1.0, Spec).Size() / PeakN, TEXT("x"), 0.75, 0.01);

	// Beides zugleich: Der Reifen kann nicht mehr als seine größte Kraft.
	const FVector2D Both = Along(10.0) + Across(8.0);
	const FVector2D ForceN = USLTireModel::GetForceN(Both, LoadN, 1.0, Spec);
	const double Share = (ForceN / (Spec.Grip * LoadN * USLTireModel::GetLoadFactor(LoadN, Spec))).Size();
	Log.AddRange(TEXT("Ausnutzung beim Bremsen in der Kurve"), Share, TEXT("x"), 0.7, 1.001);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLVehicleImpactTest, "SL.Vehicle.041.Impact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLVehicleImpactTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleTests;
	constexpr double WallM = 40.0;

	// Einmal schnell, einmal so langsam, dass es kein Aufprall ist.
	for (const double ImpactKmh : { 30.0, 3.0 })
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(100.0);
		AActor* const Wall = Rig.AddWall(WallM);
		ASLVehicle* const Vehicle = Rig.SpawnVehicle(*this);
		if (Vehicle == nullptr)
		{
			return false;
		}
		const TStrongObjectPtr<USLTestListener> Listener(NewObject<USLTestListener>());
		USLEventBus* const Bus = USLEventBus::Get(&Rig.GetWorld());
		FSLEventHandle Handle = Bus->Subscribe(SLTags::Event_Vehicle_Impact, FSLEventDelegate::CreateUObject(Listener.Get(), &USLTestListener::OnEvent));

		// Tempo halten, bis die Wand das Auto stoppt.
		double LastKmh = 0.0;
		for (int32 Frame = 0; Frame < 3600; ++Frame)
		{
			const double Kmh = FSLVehicleTestRig::GetSpeedKmh(*Vehicle);
			if (LastKmh > ImpactKmh * 0.8 && Kmh < LastKmh * 0.5)
			{
				break;
			}
			LastKmh = Kmh;
			FSLVehicleTestRig::Drive(*Vehicle, FMath::Clamp((ImpactKmh - Kmh) * 0.2, 0.0, 1.0));
			Rig.Tick();
		}
		FSLVehicleTestRig::Drive(*Vehicle, 0.0);
		Rig.Run(0.2);

		// Aufpralle sammelt der Bus 0,1 s lang. Der Test wartet darauf nicht, sondern gibt eine spätere Uhrzeit vor.
		Bus->DispatchQueued(FPlatformTime::Seconds() + 1.0);

		// Beim Aufprall kann die Front eintauchen und zusätzlich die Straße berühren. Hier zählt nur die Wand.
		const TArray<FSLHitInfo> WallHits = Listener->Hits.FilterByPredicate([Wall](const FSLHitInfo& Hit) { return Hit.Target == Wall; });
		const bool bCounts = ImpactKmh >= FSLImpactFilter::MinSpeedKmh;
		TestEqual(FString::Printf(TEXT("Meldungen bei %.0f km/h"), ImpactKmh), WallHits.Num(), bCounts ? 1 : 0);
		if (bCounts && !WallHits.IsEmpty())
		{
			TestTrue(TEXT("Verursacher ist das Auto"), WallHits[0].Instigator == Vehicle);
			TestTrue(TEXT("Impuls vorhanden"), !WallHits[0].Impulse.IsNearlyZero());
			FSLMeasureLog Log(*this, Folder, TEXT("Impact"));
			Log.AddTarget(TEXT("Gemeldetes Tempo"), WallHits[0].SpeedKmh, TEXT("km/h"), LastKmh, 0.1);
		}
		Bus->Unsubscribe(Handle);
	}

	// Kleben zwei Autos aneinander, bleibt es bei einer Meldung, außer der nächste Schlag ist viel stärker.
	FSLImpactFilter Filter;
	const UObject* const First = GetDefault<AActor>();
	const UObject* const Second = GetDefault<ASLVehicle>();
	TestFalse(TEXT("Unter 5 km/h kein Aufprall"), Filter.Accept(First, 4.9, 0.0));
	TestTrue(TEXT("Erster Aufprall"), Filter.Accept(First, 20.0, 0.0));
	TestFalse(TEXT("Derselbe Aufprall im naechsten Bild"), Filter.Accept(First, 25.0, 0.02));
	TestTrue(TEXT("Anderer Gegner"), Filter.Accept(Second, 6.0, 0.02));
	TestTrue(TEXT("Viel staerkerer Schlag"), Filter.Accept(First, 40.0, 0.1));
	TestTrue(TEXT("Nach einer halben Sekunde wieder"), Filter.Accept(First, 10.0, 0.7));
	return true;
}

#endif
