// Tests für Modul 042 (Autos). Start über Tools/Test.ps1 -Filter SL.Vehicle.042
// Alle Messwerte landen in Saved/Messwerte/042_Autos.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/World.h"
#include "Interfaces/SLNightLights.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "SLCar.h"
#include "SLCarDashboard.h"
#include "SLCarLightsComponent.h"
#include "SLCarLookComponent.h"
#include "SLCarModel.h"
#include "SLCarNames.h"
#include "SLCarPaintSet.h"
#include "SLCarSubsystem.h"
#include "SLFuelComponent.h"
#include "SLMeasureLog.h"
#include "SLNightLightSubsystem.h"
#include "SLSeatLayout.h"
#include "SLServices.h"
#include "SLVehicleMovement.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleTestRig.h"
#include "UObject/Package.h"

namespace SLCarTests
{
	const TCHAR* const Folder = TEXT("042_Autos");

	struct FCar
	{
		const TCHAR* Name;
		ESLCarClass CarClass;
		/** Zeit von 0 auf 100 km/h laut Modul 042. */
		double AccelSec;
	};

	const FCar AllCars[] = {
		{ TEXT("Halden_Kiesel"), ESLCarClass::Compact, 13.0 },
		{ TEXT("Salto_Mino"), ESLCarClass::Compact, 13.0 },
		{ TEXT("Brasa_Corrente"), ESLCarClass::Sedan, 7.5 },
		{ TEXT("Halden_Kontor"), ESLCarClass::Sedan, 7.5 },
		{ TEXT("Nordkai_Lotse"), ESLCarClass::OffRoad, 9.5 },
		{ TEXT("Brasa_Cumbre"), ESLCarClass::OffRoad, 9.5 },
		{ TEXT("Nordkai_Frachter"), ESLCarClass::Van, 14.0 },
		{ TEXT("Halden_Packer"), ESLCarClass::Van, 14.0 },
		{ TEXT("Salto_GT"), ESLCarClass::Sports, 3.9 },
		{ TEXT("Brasa_Fulgor"), ESLCarClass::Sports, 3.9 }
	};

	constexpr double FrameSec = 1.0 / 60.0;

	template <typename AssetType>
	const AssetType* LoadCarAsset(FAutomationTestBase& Test, const FString& Name)
	{
		const FString PackageName = TEXT("/Game/SL/Vehicle/042_Autos/") + Name;
		const AssetType* const Asset = FPackageName::DoesPackageExist(PackageName) ? LoadObject<AssetType>(nullptr, *(PackageName + TEXT(".") + Name)) : nullptr;
		if (Asset == nullptr)
		{
			Test.AddError(FString::Printf(TEXT("%s fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"), *Name));
		}
		return Asset;
	}

	/** Hält 100 km/h wie ein Tempomat. */
	void HoldSpeed(FSLVehicleTestRig& Rig, const ASLCar& Car, double Seconds)
	{
		constexpr double TargetKmh = 100.0;
		constexpr double ThrottlePerKmh = 0.08;
		double Base01 = 0.2;
		for (int32 Frame = FMath::RoundToInt32(Seconds / FrameSec); Frame > 0; --Frame)
		{
			const double MissingKmh = TargetKmh - FSLVehicleTestRig::GetSpeedKmh(Car);
			Base01 = FMath::Clamp(Base01 + MissingKmh * 0.0005, 0.0, 1.0);
			FSLVehicleTestRig::Drive(Car, FMath::Clamp(Base01 + MissingKmh * ThrottlePerKmh, 0.0, 1.0));
			Rig.Tick();
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarAllAccelTest, "SL.Vehicle.042.AllAccel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarAllAccelTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;

	FSLMeasureLog Log(*this, Folder, TEXT("AllAccel"));
	for (const FCar& Item : AllCars)
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(600.0);
		ASLCar* const Car = Rig.SpawnCar(*this, Item.Name);
		if (Car == nullptr)
		{
			return false;
		}
		TestTrue(TEXT("Fahrzeugklasse"), Car->GetModel()->CarClass == Item.CarClass);
		Log.AddTarget(FString::Printf(TEXT("%s: 0 bis 100 km/h"), Item.Name), Rig.MeasureAccelSec(*Car, 100.0), TEXT("s"), Item.AccelSec);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarDashboardSpeedTest, "SL.Vehicle.042.DashboardSpeed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarDashboardSpeedTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;
	constexpr double EndKmh = 200.0;
	constexpr double MaxSec = 40.0;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(1500.0);
	const ASLCar* const Car = Rig.SpawnCar(*this, TEXT("Salto_GT"));
	if (Car == nullptr)
	{
		return false;
	}
	TestEqual(TEXT("Drehzahl vor dem Start"), Car->GetDashboard().GetShownRpm(), 0.0, 1.0);

	double WorstKmh = 0.0;
	double WorstRpm = 0.0;
	double SpeedKmh = 0.0;
	for (int32 Frame = 0; SpeedKmh < EndKmh && Frame * FrameSec < MaxSec; ++Frame)
	{
		FSLVehicleTestRig::Drive(*Car, 1.0);
		Rig.Tick();
		SpeedKmh = FSLVehicleTestRig::GetSpeedKmh(*Car);
		WorstKmh = FMath::Max(WorstKmh, FMath::Abs(Car->GetDashboard().GetShownKmh() - SpeedKmh));
		WorstRpm = FMath::Max(WorstRpm, Car->GetDashboard().GetShownRpm());
	}
	FSLMeasureLog Log(*this, Folder, TEXT("DashboardSpeed"));
	Log.AddRange(TEXT("Erreichtes Tempo"), SpeedKmh, TEXT("km/h"), EndKmh, EndKmh + 5.0);
	Log.AddRange(TEXT("Groesste Abweichung des Tachos"), WorstKmh, TEXT("km/h"), 0.0, 1.0);
	Log.AddRange(TEXT("Hoechste Drehzahl"), WorstRpm, TEXT("1/min"), 4000.0, 10000.0);
	Log.AddRange(TEXT("Abweichung der Tankanzeige"), FMath::Abs(Car->GetDashboard().GetShownFuel01() - Car->GetFuel().GetFuel01()) * 100.0, TEXT("%"), 0.0, 1.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarLightsAutoTest, "SL.Vehicle.042.LightsAuto",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarLightsAutoTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;
	constexpr double MaxWaitSec = 10.0;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(500.0);
	ASLCar* const Car = Rig.SpawnCar(*this, TEXT("Brasa_Corrente"));
	if (Car == nullptr)
	{
		return false;
	}
	// Die leere Testwelt startet kein Spiel, deshalb von Hand.
	auto* const NightLights = Rig.GetWorld().GetSubsystem<USLNightLightSubsystem>();
	if (!TestNotNull(TEXT("USLNightLightSubsystem"), NightLights))
	{
		return false;
	}
	NightLights->OnWorldBeginPlay(Rig.GetWorld());
	ISLNightLights* const Lights = USLServices::Find<ISLNightLights>(Car);
	USLCarLightsComponent& Lamps = Car->GetLights();
	const auto CountSec = [&Rig](TFunctionRef<bool()> IsDone)
	{
		double Seconds = 0.0;
		for (; !IsDone() && Seconds < MaxWaitSec; Seconds += FrameSec)
		{
			Rig.Tick();
		}
		return Seconds;
	};

	// Motor an im Hellen, danach steht das Auto plötzlich in einem Tunnel.
	FSLVehicleTestRig::Drive(*Car, 0.0, 0.5);
	Car->GetWheeledMovement()->SetEngineOn(true);
	Rig.Run(1.0);
	TestTrue(TEXT("Motor laeuft"), Car->GetWheeledMovement()->IsEngineOn());
	TestTrue(TEXT("Am Tag kein Licht"), Lights->GetHeadlights(*Car) == ESLHeadlights::Off && Lamps.GetLamps().Head01 == 0.0f);
	AActor* const Tunnel[] = {
		Rig.AddBlock(FVector(0.0, 0.0, 500.0), FRotator::ZeroRotator, FVector(3000.0, 600.0, 50.0)),
		Rig.AddBlock(FVector(0.0, -600.0, 275.0), FRotator::ZeroRotator, FVector(3000.0, 50.0, 275.0)),
		Rig.AddBlock(FVector(0.0, 600.0, 275.0), FRotator::ZeroRotator, FVector(3000.0, 50.0, 275.0))
	};
	FSLMeasureLog Log(*this, Folder, TEXT("LightsAuto"));
	Log.AddRange(TEXT("Abblendlicht im Dunkeln an nach"), CountSec([&]() { return Lights->GetHeadlights(*Car) == ESLHeadlights::Low && Lamps.GetLamps().Head01 > 0.0f; }), TEXT("s"), 0.0, 1.0);
	for (AActor* const Block : Tunnel)
	{
		Block->Destroy();
	}
	Log.AddRange(TEXT("Hinter dem Tunnel aus nach"), CountSec([&]() { return Lights->GetHeadlights(*Car) == ESLHeadlights::Off; }), TEXT("s"), 4.0, 6.0);

	// Wer selbst schaltet, behält recht.
	Lights->SetHeadlights(*Car, ESLHeadlights::High);
	Rig.Run(8.0);
	TestTrue(TEXT("Fernlicht vom Fahrer bleibt an"), Lights->GetHeadlights(*Car) == ESLHeadlights::High);

	// Bremslicht ab 5 % Pedalweg, in Fahrt. Im Stand hält das Auto sich selbst mit der Bremse, dann leuchtet es immer.
	for (const double Pedal01 : { 0.0, 0.03, 0.04, 0.06, 0.5 })
	{
		FSLVehicleTestRig::Drive(*Car, 0.4);
		Rig.Run(2.0);
		FSLVehicleTestRig::Drive(*Car, 0.0, Pedal01);
		Rig.Run(0.3);
		TestEqual(FString::Printf(TEXT("Bremslicht bei %.0f %% Pedal"), Pedal01 * 100.0), Lamps.GetLamps().Brake01, Pedal01 >= USLCarLightsComponent::BrakePedal01 ? 1.0f : 0.0f);
	}

	// Blinker: Abstand zwischen dem ersten und dem letzten Aufleuchten in zehn Sekunden
	constexpr double BlinkTestSec = 10.0;
	Lamps.SetIndicator(ESLIndicator::Hazard);
	TArray<double> FlashSec;
	bool bWasOn = false;
	for (int32 Frame = 0; Frame < FMath::RoundToInt32(BlinkTestSec / FrameSec); ++Frame)
	{
		Rig.Tick();
		const bool bOn = Lamps.GetLamps().Left01 > 0.0f;
		if (bOn && !bWasOn)
		{
			FlashSec.Add(Frame * FrameSec);
		}
		bWasOn = bOn;
		TestEqual(TEXT("Warnblinker beide Seiten"), Lamps.GetLamps().Left01, Lamps.GetLamps().Right01);
	}
	const double BlinkHz = FlashSec.Num() > 1 ? (FlashSec.Num() - 1) / (FlashSec.Last() - FlashSec[0]) : 0.0;
	Log.AddTarget(TEXT("Blinker"), BlinkHz, TEXT("Hz"), USLCarLightsComponent::BlinkHz);

	// Nach der Kurve springt der Blinker zurück.
	Lamps.SetIndicator(ESLIndicator::Right);
	Rig.Run(1.0);
	TestTrue(TEXT("Blinkt rechts"), Lamps.GetIndicator() == ESLIndicator::Right);
	FSLVehicleTestRig::Drive(*Car, 0.0, 1.0, 1.0);
	Rig.Run(2.0);
	TestTrue(TEXT("In der Kurve noch an"), Lamps.GetIndicator() == ESLIndicator::Right);
	FSLVehicleTestRig::Drive(*Car, 0.0, 1.0, 0.0);
	Rig.Run(2.0);
	TestTrue(TEXT("Nach der Kurve aus"), Lamps.GetIndicator() == ESLIndicator::Off);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarFuelRangeTest, "SL.Vehicle.042.FuelRange",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarFuelRangeTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;
	constexpr double StartSec = 30.0;
	constexpr double MeasureSec = 40.0;

	FSLMeasureLog Log(*this, Folder, TEXT("FuelRange"));
	for (const FCar& Item : AllCars)
	{
		FSLVehicleTestRig Rig;
		Rig.AddRoad(2500.0);
		ASLCar* const Car = Rig.SpawnCar(*this, Item.Name);
		if (Car == nullptr)
		{
			return false;
		}
		// Normfahrt: gleichmäßig 100 km/h. Ein Stück genügt, der Verbrauch ist dabei konstant.
		HoldSpeed(Rig, *Car, StartSec);
		const double StartLiters = Car->GetFuel().GetLiters();
		const double StartCm = Car->GetActorLocation().X;
		HoldSpeed(Rig, *Car, MeasureSec);
		const double DrivenKm = (Car->GetActorLocation().X - StartCm) / 100000.0;
		const double LitersPer100Km = (StartLiters - Car->GetFuel().GetLiters()) / DrivenKm * 100.0;
		const USLCarModel& Model = *Car->GetModel();
		Log.AddTarget(FString::Printf(TEXT("%s: auf 100 km"), Item.Name), LitersPer100Km, TEXT("l"), Model.LitersPer100Km * Model.FuelGameFactor);
	}

	// Leerer Tank
	FSLVehicleTestRig Rig;
	Rig.AddRoad(1000.0);
	ASLCar* const Car = Rig.SpawnCar(*this, TEXT("Brasa_Corrente"));
	if (Car == nullptr)
	{
		return false;
	}
	FSLVehicleTestRig::Drive(*Car, 0.3);
	Rig.Run(2.0);
	Car->GetFuel().SetLiters(0.0);
	double RunSec = 0.0;
	for (; Car->GetWheeledMovement()->IsEngineOn() && RunSec < 20.0; RunSec += FrameSec)
	{
		Rig.Tick();
	}
	Log.AddTarget(TEXT("Motor mit leerem Tank aus nach"), RunSec, TEXT("s"), 5.0);
	Rig.Run(3.0);
	TestFalse(TEXT("Startet nicht mehr"), Car->GetWheeledMovement()->IsEngineOn());
	TestEqual(TEXT("Getankt"), Car->GetFuel().Refuel(1000.0), Car->GetFuel().GetTankL(), 0.01);
	Rig.Run(0.5);
	TestTrue(TEXT("Startet nach dem Tanken"), Car->GetWheeledMovement()->IsEngineOn());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarDoorClearanceTest, "SL.Vehicle.042.DoorClearance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarDoorClearanceTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;
	/** Türblatt samt Verkleidung und Fuge. */
	constexpr double GapCm = 2.0;
	constexpr double StepDeg = 5.0;

	FSLMeasureLog Log(*this, Folder, TEXT("DoorClearance"));
	for (const FCar& Item : AllCars)
	{
		const USLCarModel* const Model = LoadCarAsset<USLCarModel>(*this, FString(TEXT("DA_Car_")) + Item.Name);
		if (Model == nullptr)
		{
			return false;
		}
		const USLSeatLayout* const Layout = Model->MakeSeatLayout(*GetTransientPackage());
		int32 Hits = 0;
		for (int32 Index = 0; Index < Layout->Doors.Num(); ++Index)
		{
			const FSLDoorSpec& Door = Layout->Doors[Index];
			const FVector ClosedEnd = Door.HingeCm - FVector(Door.LengthCm, 0.0, 0.0);
			for (double Deg = StepDeg; Deg <= Layout->MaxDoorDeg; Deg += StepDeg)
			{
				const FVector End = Door.Turn(ClosedEnd, Deg);
				// Die Tür dreht sich nach außen, nie in die Karosserie.
				Hits += End.Y * Door.GetSide() < Door.HingeCm.Y * Door.GetSide() ? 1 : 0;
				for (int32 Other = 0; Other < Layout->Doors.Num(); ++Other)
				{
					const FSLDoorSpec& Next = Layout->Doors[Other];
					if (Other == Index || Next.GetSide() != Door.GetSide())
					{
						continue;
					}
					for (double OtherDeg = 0.0; OtherDeg <= Layout->MaxDoorDeg; OtherDeg += StepDeg)
					{
						FVector OnDoor;
						FVector OnNext;
						const FVector NextHinge(Next.HingeCm.X, Next.HingeCm.Y, Door.HingeCm.Z);
						FVector NextEnd = Next.Turn(Next.HingeCm - FVector(Next.LengthCm, 0.0, 0.0), OtherDeg);
						NextEnd.Z = Door.HingeCm.Z;
						FMath::SegmentDistToSegmentSafe(Door.HingeCm, End, NextHinge, NextEnd, OnDoor, OnNext);
						Hits += FVector::Dist(OnDoor, OnNext) < GapCm ? 1 : 0;
					}
				}
			}
		}
		Log.AddRange(FString::Printf(TEXT("%s: %d Tueren, Durchdringungen"), Item.Name, Layout->Doors.Num()), Hits, TEXT(""), 0.0, 0.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarPartsTest, "SL.Vehicle.042.Parts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarPartsTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(100.0);
	ASLCar* const Car = Rig.SpawnCar(*this, TEXT("Brasa_Corrente"));
	if (Car == nullptr)
	{
		return false;
	}
	USLCarPartsComponent& Parts = Car->GetParts();
	TestEqual(TEXT("Vier Tueren mit Scheibe"), Parts.GetWindowCount(), 4);
	for (const ESLCarLid Lid : { ESLCarLid::Hood, ESLCarLid::Trunk })
	{
		Parts.SetLidOpen(Lid, true);
		Rig.Tick();
		TestTrue(TEXT("Klappe bewegt sich langsam"), Parts.GetLid01(Lid) > 0.0 && Parts.GetLid01(Lid) < 0.1);
		Rig.Run(2.0);
		TestEqual(TEXT("Klappe offen"), Parts.GetLid01(Lid), 1.0);
		Parts.SetLidOpen(Lid, false);
		Rig.Run(2.0);
		TestEqual(TEXT("Klappe zu"), Parts.GetLid01(Lid), 0.0);
	}
	for (const ESLCarWindow State : { ESLCarWindow::Open, ESLCarWindow::Closed, ESLCarWindow::Cracked, ESLCarWindow::Broken })
	{
		Parts.SetWindow(1, State);
		TestTrue(TEXT("Zustand der Scheibe"), Parts.GetWindow(1) == State);
	}
	Parts.SetWindow(1, ESLCarWindow::Closed);
	TestTrue(TEXT("Kaputt bleibt kaputt"), Parts.GetWindow(1) == ESLCarWindow::Broken);
	Parts.RepairWindows();
	TestTrue(TEXT("Nach der Werkstatt heil"), Parts.GetWindow(1) == ESLCarWindow::Closed);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarNamesTest, "SL.Vehicle.042.Names",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarNamesTest::RunTest(const FString& Parameters)
{
	/** So benennen verschiedene Hersteller ihre Knochen: vier Räder, vier Türen, Haube, Kofferraum, Lenkrad. */
	struct FStyle
	{
		const TCHAR* Label;
		const TCHAR* Names[11];
	};
	const FStyle Styles[] = {
		{ TEXT("Kurz"), { TEXT("Wheel_FL"), TEXT("Wheel_FR"), TEXT("Wheel_RL"), TEXT("Wheel_RR"), TEXT("Door_FL"), TEXT("Door_FR"), TEXT("Door_RL"), TEXT("Door_RR"), TEXT("Hood"), TEXT("Trunk"), TEXT("SteeringWheel") } },
		{ TEXT("Ausgeschrieben"), { TEXT("wheel_front_left_jnt"), TEXT("wheel_front_right_jnt"), TEXT("wheel_back_left_jnt"), TEXT("wheel_back_right_jnt"), TEXT("front_left_door"), TEXT("front_right_door"), TEXT("back_left_door"), TEXT("back_right_door"), TEXT("bonnet_jnt"), TEXT("tailgate_jnt"), TEXT("steering_wheel_jnt") } },
		{ TEXT("Engine"), { TEXT("PhysWheel_FL"), TEXT("PhysWheel_FR"), TEXT("PhysWheel_BL"), TEXT("PhysWheel_BR"), TEXT("LeftDoorFront"), TEXT("RightDoorFront"), TEXT("LeftDoorBack"), TEXT("RightDoorBack"), TEXT("HoodBone"), TEXT("BootLid"), TEXT("Steering") } }
	};
	const FVector Places[] = { FVector(140.0, -78.0, 33.0), FVector(140.0, 78.0, 33.0), FVector(-135.0, -77.0, 33.0), FVector(-135.0, 77.0, 33.0), FVector(80.0, -85.0, 40.0), FVector(80.0, 85.0, 40.0),
		FVector(-28.0, -85.0, 40.0), FVector(-28.0, 85.0, 40.0), FVector(75.0, 0.0, 95.0), FVector(-150.0, 0.0, 100.0), FVector(40.0, -38.0, 88.0) };
	const FVector Hinges[] = { FVector(76.0, -88.0, 28.0), FVector(76.0, 88.0, 28.0), FVector(-34.0, -88.0, 28.0), FVector(-34.0, 88.0, 28.0) };

	for (const FStyle& Style : Styles)
	{
		TArray<FSLCarBone> Bones;
		Bones.Add({ TEXT("Root"), FVector::ZeroVector });
		// Rückwärts, damit nicht die Reihenfolge im Skelett entscheidet.
		for (int32 Index = UE_ARRAY_COUNT(Places) - 1; Index >= 0; --Index)
		{
			Bones.Add({ Style.Names[Index], Places[Index] });
		}
		const FSLCarBones Found = FSLCarNames::FindBones(Bones, FSLCarBones(), Hinges);
		const auto Check = [&](FName Name, int32 Index)
		{
			TestEqual(FString::Printf(TEXT("%s: %s"), Style.Label, Style.Names[Index]), Name.ToString(), FString(Style.Names[Index]));
		};
		if (!TestEqual(TEXT("Vier Raeder"), Found.Wheels.Num(), 4) || !TestEqual(TEXT("Vier Tueren"), Found.Doors.Num(), 4))
		{
			return false;
		}
		for (int32 Index = 0; Index < 4; ++Index)
		{
			Check(Found.Wheels[Index], Index);
			Check(Found.Doors[Index], Index + 4);
		}
		Check(Found.Hood, 8);
		Check(Found.Trunk, 9);
		Check(Found.SteeringWheel, 10);
	}

	// Ein eingetragener Name geht vor.
	FSLCarBones Wanted;
	Wanted.Hood = TEXT("Motorhaube_1");
	const FSLCarBone Lone[] = { { TEXT("Hood"), FVector(75.0, 0.0, 95.0) } };
	TestEqual(TEXT("Eingetragener Name"), FSLCarNames::FindBones(Lone, Wanted, {}).Hood.ToString(), FString(TEXT("Motorhaube_1")));

	const FName Scalars[] = { TEXT("HeadlightIntensity"), TEXT("BrakeLight"), TEXT("Blinker_Left"), TEXT("TurnSignalRight"), TEXT("ReverseLights"), TEXT("TailLightBrightness"), TEXT("DirtAmount"), TEXT("Roughness"),
		TEXT("BlackLevel") };
	const FName Colors[] = { TEXT("PaintColor"), TEXT("GlassTint") };
	const FSLCarParams Params = FSLCarNames::FindParams(Scalars, Colors, FSLCarParams());
	const auto CheckOnly = [&](const TCHAR* Label, const TArray<FName>& Names, const TCHAR* Expected)
	{
		TestTrue(Label, Names.Num() == 1 && Names[0] == Expected);
	};
	CheckOnly(TEXT("Scheinwerfer"), Params.HeadLight, TEXT("HeadlightIntensity"));
	CheckOnly(TEXT("Bremslicht"), Params.BrakeLight, TEXT("BrakeLight"));
	CheckOnly(TEXT("Blinker links"), Params.LeftBlinker, TEXT("Blinker_Left"));
	CheckOnly(TEXT("Blinker rechts"), Params.RightBlinker, TEXT("TurnSignalRight"));
	CheckOnly(TEXT("Rueckfahrlicht"), Params.ReverseLight, TEXT("ReverseLights"));
	CheckOnly(TEXT("Ruecklicht"), Params.TailLight, TEXT("TailLightBrightness"));
	CheckOnly(TEXT("Schmutz"), Params.Dirt, TEXT("DirtAmount"));
	CheckOnly(TEXT("Lack"), Params.Paint, TEXT("PaintColor"));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarPaintsTest, "SL.Vehicle.042.Paints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarPaintsTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;
	const USLCarPaintSet* const Paints = LoadCarAsset<USLCarPaintSet>(*this, TEXT("DA_CarPaints"));
	if (Paints == nullptr)
	{
		return false;
	}
	FSLMeasureLog Log(*this, Folder, TEXT("Paints"));
	for (const FCar& Item : AllCars)
	{
		const TArray<int32> Allowed = Paints->GetPaintsFor(Item.CarClass);
		Log.AddRange(FString::Printf(TEXT("%s: Lacke"), Item.Name), Allowed.Num(), TEXT(""), 24.0, 1000.0);
		TSet<int32> Seen;
		constexpr int32 RollCount = 2000;
		for (int32 Roll = 0; Roll < RollCount; ++Roll)
		{
			const int32 Paint = Paints->Choose(Item.CarClass, (Roll + 0.5) / RollCount);
			TestTrue(TEXT("Nur passende Lacke"), Allowed.Contains(Paint));
			Seen.Add(Paint);
		}
		TestEqual(TEXT("Jeder Lack kommt vor"), Seen.Num(), Allowed.Num());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLCarSaveTest, "SL.Vehicle.042.Save",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLCarSaveTest::RunTest(const FString& Parameters)
{
	using namespace SLCarTests;

	FSLVehicleTestRig Rig;
	Rig.AddRoad(100.0);
	ASLCar* const Car = Rig.SpawnCar(*this, TEXT("Brasa_Corrente"));
	ASLCar* const Other = Rig.SpawnCar(*this, TEXT("Salto_GT"), FVector(0.0, 5.0, 0.0));
	auto* const Cars = Rig.GetWorld().GetSubsystem<USLCarSubsystem>();
	if (Car == nullptr || Other == nullptr || !TestNotNull(TEXT("Verwaltung der Autos"), Cars))
	{
		return false;
	}
	TestEqual(TEXT("Angemeldete Autos"), Cars->GetCarCount(), 2);
	Car->GetFuel().SetLiters(12.5);
	Car->GetLook().SetDirt01(0.8);
	Car->GetLook().SetPaint(3);
	Car->GetParts().SetWindow(2, ESLCarWindow::Broken);
	const double OtherLiters = Other->GetFuel().GetLiters();
	TArray<uint8> Bytes;
	FMemoryWriter Writer(Bytes);
	Cars->WriteSave(Writer);

	Car->GetFuel().SetLiters(40.0);
	Car->GetLook().SetDirt01(0.0);
	Car->GetLook().SetPaint(0);
	Car->GetParts().RepairWindows();
	Other->GetFuel().SetLiters(1.0);
	FMemoryReader Reader(Bytes);
	Cars->ReadSave(Reader, 1);
	Rig.Tick();
	TestEqual(TEXT("Tank"), Car->GetFuel().GetLiters(), 12.5, 0.01);
	TestEqual(TEXT("Schmutz"), Car->GetLook().GetDirt01(), 0.8, 0.01);
	TestEqual(TEXT("Lack"), Car->GetLook().GetPaint(), 3);
	TestTrue(TEXT("Scheibe"), Car->GetParts().GetWindow(2) == ESLCarWindow::Broken);
	TestEqual(TEXT("Tank des anderen Autos"), Other->GetFuel().GetLiters(), OtherLiters, 0.01);
	return true;
}

#endif
