// Tests für Modul 050 (Ein- und Aussteigen). Start über Tools/Test.ps1 -Filter SL.Vehicle.050
// Der Spieler drückt echte Tasten, Figur und Auto kommen aus dem Code. Alle Messwerte landen in Saved/Messwerte/050_Ein-und-Aussteigen.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/PlatformTime.h"
#include "Misc/AutomationTest.h"
#include "SLCharacter.h"
#include "SLEntryTestRig.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLMeasureLog.h"
#include "SLSeatLayout.h"
#include "SLTestListener.h"
#include "SLVehicle.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleSeatComponent.h"

namespace SLVehicleEntryTests
{
	const TCHAR* const Folder = TEXT("050_Ein-und-Aussteigen");

	// Messwerte aus dem Modul
	constexpr double EnterSec = 1.8;
	constexpr double ExitSec = 1.5;
	constexpr double ToleranceSec = 0.2;
	constexpr double MaxSeatGapCm = 2.0;
	constexpr double MaxControlSec = 0.3;
	constexpr double ForceOpenSec = 2.5;
	constexpr double ClimbSec = 3.0;

	/** Schneller als 10 m/s bewegt sich die Figur neben dem Auto nie. Ein größerer Schritt wäre ein Teleport. */
	constexpr double MaxStepCm = 10.0;

	/** Hier steht die Figur in den meisten Tests am Anfang: 2 m neben dem Auto auf der Fahrerseite. */
	const FVector BesideCar(-50.0, -290.0, 0.0);

	void AddTime(FSLMeasureLog& Log, const FString& What, double Seconds, double TargetSec)
	{
		Log.AddTarget(What, Seconds, TEXT("s"), TargetSec, ToleranceSec / TargetSec);
	}

	void AddStep(FSLMeasureLog& Log, const FString& What, const FSLEntryTestRig::FReading& Reading)
	{
		Log.AddRange(What + TEXT(": groesster Weg in einem Bild"), Reading.MaxStepCm, TEXT("cm"), 0.0, MaxStepCm);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryTimeTest, "SL.Vehicle.050.EnterTime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryTimeTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr int32 RunCount = 10;
	FSLMeasureLog Log(*this, Folder, TEXT("EnterTime"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, BesideCar))
	{
		return false;
	}
	USLTestListener* const Entered = Rig.Listen(SLTags::Event_Vehicle_Entered);
	USLTestListener* const Exited = Rig.Listen(SLTags::Event_Vehicle_Exited);
	for (int32 Run = 1; Run <= RunCount; ++Run)
	{
		const FString Name = FString::Printf(TEXT("Lauf %d"), Run);
		Rig.PlaceCharacter(Rig.GetStandCm());

		Rig.PressInteract();
		FSLEntryTestRig::FReading Enter = Rig.RunUntil(ESLEntryPhase::CloseDoor);
		const FSLEntryTestRig::FReading Close = Rig.RunUntil(ESLEntryPhase::Seated);
		Enter.Seconds += Close.Seconds + FSLEntryTestRig::FrameSec;
		AddTime(Log, Name + TEXT(": Einsteigen von der Tuer aus"), Enter.Seconds, EnterSec);
		Log.AddRange(Name + TEXT(": Kontrolle nach dem Hinsetzen"), Close.Seconds, TEXT("s"), 0.0, MaxControlSec);
		Log.AddRange(Name + TEXT(": Huefte zum Sitz"), Rig.GetSeatGapCm(), TEXT("cm"), 0.0, MaxSeatGapCm);
		AddStep(Log, Name + TEXT(" Einsteigen"), Enter);
		TestTrue(Name + TEXT(": Spieler steuert das Auto"), Rig.IsDriving());

		const FSLEntryTestRig::FReading Exit = Rig.Exit();
		AddTime(Log, Name + TEXT(": Aussteigen"), Exit.Seconds, ExitSec);
		AddStep(Log, Name + TEXT(" Aussteigen"), Exit);
		Rig.TestOnFoot(*this, *Name);
	}
	TestEqual(TEXT("Vehicle.Entered"), Entered->CallCount, RunCount);
	TestEqual(TEXT("Vehicle.Exited"), Exited->CallCount, RunCount);

	// Aus der Entfernung läuft die Figur selbst zur Tür, auch um das Auto herum.
	const FVector Starts[] = { FVector(-60.0, -380.0, 0.0), FVector(320.0, -220.0, 0.0), FVector(-60.0, 330.0, 0.0), FVector(-400.0, 100.0, 0.0) };
	for (const FVector& Start : Starts)
	{
		const FString Name = FString::Printf(TEXT("Start bei %.0f, %.0f"), Start.X, Start.Y);
		Rig.PlaceCharacter(Start);
		const FSLEntryTestRig::FReading Enter = Rig.Enter();
		TestTrue(Name + TEXT(": laeuft zuerst zur Tuer"), !Enter.Phases.IsEmpty() && Enter.Phases[0] == ESLEntryPhase::Approach);
		TestTrue(Name + TEXT(": Spieler steuert das Auto"), Rig.IsDriving());
		AddStep(Log, Name, Enter);
		Rig.Exit();
		Rig.TestOnFoot(*this, *Name);
	}
	Rig.PlaceCharacter(FVector(0.0, -450.0, 0.0));
	Rig.PressInteract();
	TestTrue(TEXT("Mehr als 3 m entfernt beginnt kein Einstieg"), Rig.GetPhase() == ESLEntryPhase::None);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryHandTest, "SL.Vehicle.050.HandContact",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryHandTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr double MinClosePct = 95.0;
	/** Auch die übrigen 5 % der Bilder dürfen nicht weit daneben liegen. */
	constexpr double MaxGripCm = 5.0;
	constexpr int32 RunCount = 12;
	FSLMeasureLog Log(*this, Folder, TEXT("HandContact"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, BesideCar))
	{
		return false;
	}
	FSLEntryTestRig::FReading Sum;
	for (int32 Run = 0; Run < RunCount; ++Run)
	{
		// Aus zwölf Richtungen, jede zweite Tür muss die Figur aufbrechen. Dann hält sie den Griff länger.
		Rig.GetCar().GetSeats()->SetForeign(Run % 2 == 1);
		const double AngleRad = FMath::DegreesToRadians(-90.0 + 180.0 * Run / (RunCount - 1));
		Rig.PlaceCharacter(Rig.GetStandCm() + FVector(FMath::Sin(AngleRad), -FMath::Cos(AngleRad), 0.0) * 120.0);
		const FSLEntryTestRig::FReading Enter = Rig.Enter();
		TestTrue(FString::Printf(TEXT("Lauf %d: Hand am Griff"), Run + 1), Enter.GripCount > 0);
		Sum.GripCount += Enter.GripCount;
		Sum.CloseGripCount += Enter.CloseGripCount;
		Log.AddRange(FString::Printf(TEXT("Lauf %d: groesster Abstand zum Griff"), Run + 1), Enter.MaxGripCm, TEXT("cm"), 0.0, MaxGripCm);
		Rig.Exit();
	}
	Log.AddRange(TEXT("Bilder mit hoechstens 2 cm Abstand"), Sum.GetCloseGripPct(), TEXT("%"), MinClosePct, 100.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryBlockedDoorTest, "SL.Vehicle.050.BlockedDoor",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryBlockedDoorTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr double WallGapCm = 50.0;
	FSLMeasureLog Log(*this, Folder, TEXT("BlockedDoor"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, FVector(-50.0, 290.0, 0.0)))
	{
		return false;
	}
	USLTestListener* const Messages = Rig.Listen(SLTags::Event_UI_Message);

	Rig.AddSideWall(-1.0, WallGapCm);
	const FSLEntryTestRig::FReading Enter = Rig.Enter();
	TestTrue(TEXT("Wand links: Figur steigt rechts ein und rutscht hinueber"), Enter.Phases.Contains(ESLEntryPhase::Slide));
	TestTrue(TEXT("Wand links: Spieler steuert das Auto"), Rig.IsDriving());
	Log.AddRange(TEXT("Wand links: Huefte zum Sitz"), Rig.GetSeatGapCm(), TEXT("cm"), 0.0, MaxSeatGapCm);
	AddStep(Log, TEXT("Wand links, Einsteigen"), Enter);

	const FSLEntryTestRig::FReading Exit = Rig.Exit();
	TestTrue(TEXT("Wand links: Figur rutscht hinueber und steigt rechts aus"), Exit.Phases.Contains(ESLEntryPhase::Slide));
	AddStep(Log, TEXT("Wand links, Aussteigen"), Exit);
	Rig.TestOnFoot(*this, TEXT("Wand links"));
	TestEqual(TEXT("Wand links: keine Meldung"), Messages->CallCount, 0);

	// Beide Seiten zu: Meldung statt Teleport.
	Rig.PlaceCharacter(FVector(-330.0, 0.0, 0.0));
	Rig.AddSideWall(1.0, WallGapCm);
	const FVector Before = Rig.GetCharacter().GetActorLocation();
	Rig.PressInteract();
	Rig.Run(0.5);
	TestTrue(TEXT("Beide Seiten zu: kein Einstieg"), Rig.GetPhase() == ESLEntryPhase::None && !Rig.IsDriving());
	TestEqual(TEXT("Beide Seiten zu: Meldung Kein Platz"), Messages->CallCount, 1);
	TestTrue(TEXT("Beide Seiten zu: Figur bleibt stehen"), FVector::Dist(Before, Rig.GetCharacter().GetActorLocation()) < MaxStepCm);
	Rig.TestOnFoot(*this, TEXT("Beide Seiten zu"));

	// Etwas stellt sich erst beim Hingehen neben die Tür. Die Figur kommt noch hin, die Tür geht aber nicht mehr auf.
	constexpr double NarrowGapCm = 75.0;
	FSLEntryTestRig LateRig;
	if (!LateRig.Spawn(*this, FVector(-330.0, -100.0, 0.0)))
	{
		return false;
	}
	USLTestListener* const LateMessages = LateRig.Listen(SLTags::Event_UI_Message);
	LateRig.PressInteract();
	LateRig.Run(0.2);
	LateRig.AddSideWall(-1.0, NarrowGapCm);
	const FSLEntryTestRig::FReading Late = LateRig.RunUntil(ESLEntryPhase::None);
	TestTrue(TEXT("Wand kommt spaeter: Tuer bleibt zu"), !Late.Phases.Contains(ESLEntryPhase::OpenDoor) && !LateRig.IsDriving());
	TestEqual(TEXT("Wand kommt spaeter: Meldung Kein Platz"), LateMessages->CallCount, 1);
	LateRig.TestOnFoot(*this, TEXT("Wand kommt spaeter"));
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryAbortTest, "SL.Vehicle.050.AbortOnMove",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryAbortTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr double MaxAbortSec = 3.0;
	constexpr double MinWalkCm = 100.0;

	// In jeder Phase vor dem Fahren kann das Auto losfahren.
	for (const ESLEntryPhase Phase : { ESLEntryPhase::Approach, ESLEntryPhase::OpenDoor, ESLEntryPhase::Sit })
	{
		const FString Name = UEnum::GetValueAsString(Phase);
		FSLEntryTestRig Rig;
		if (!Rig.Spawn(*this, BesideCar))
		{
			return false;
		}
		Rig.PressInteract();
		Rig.RunUntil(Phase);
		Rig.Run(0.1);
		FSLVehicleTestRig::Drive(Rig.GetCar(), 1.0);
		const FSLEntryTestRig::FReading Reading = Rig.RunUntil(ESLEntryPhase::None, MaxAbortSec);
		TestTrue(Name + TEXT(": bricht ab"), Rig.GetPhase() == ESLEntryPhase::None && Reading.Seconds < MaxAbortSec);
		TestTrue(Name + TEXT(": steigt nicht erst noch ein"), Phase == ESLEntryPhase::Sit || !Reading.Phases.Contains(ESLEntryPhase::Sit));
		Rig.TestOnFoot(*this, *Name);
		TestTrue(Name + TEXT(": Fahrersitz ist wieder frei"), Rig.GetCar().GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) == nullptr);

		const FVector Before = Rig.GetCharacter().GetActorLocation();
		Rig.GetCharacter().GetController()->SetControlRotation(FRotator(0.0, -90.0, 0.0));
		for (double Seconds = 0.0; Seconds < 1.0; Seconds += FSLEntryTestRig::FrameSec)
		{
			Rig.Tick(1.0);
		}
		TestTrue(Name + TEXT(": Figur gehorcht der Steuerung"), FVector::Dist2D(Before, Rig.GetCharacter().GetActorLocation()) > MinWalkCm);
	}

	// Ein Treffer bricht ebenso ab.
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, BesideCar))
	{
		return false;
	}
	Rig.PressInteract();
	Rig.RunUntil(ESLEntryPhase::OpenDoor);
	Rig.Run(0.2);
	FSLHitInfo Hit;
	Hit.Target = &Rig.GetCharacter();
	Hit.Damage = 10.0f;
	USLEventBus::Get(&Rig.GetCharacter())->BroadcastStruct(SLTags::Event_Damage_Applied, Hit);
	Rig.Tick();
	TestTrue(TEXT("Treffer: bricht ab"), Rig.GetPhase() == ESLEntryPhase::None);
	Rig.TestOnFoot(*this, TEXT("Treffer"));

	// Verschwindet das Auto unter dem Fahrer, steht dieser wieder auf der Straße.
	TestTrue(TEXT("Auto weg: sass am Steuer"), Rig.EnterNow() && Rig.IsDriving());
	Rig.Run(0.5);
	Rig.GetCar().Destroy();
	Rig.Tick();
	TestTrue(TEXT("Auto weg: Ablauf ist zu Ende"), Rig.GetPhase() == ESLEntryPhase::None);
	TestTrue(TEXT("Auto weg: Spieler steuert die Figur"), Rig.GetCharacter().GetController() != nullptr);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryTheftTest, "SL.Vehicle.050.TheftEvent",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryTheftTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr int32 Severity = 2;
	FSLMeasureLog Log(*this, Folder, TEXT("TheftEvent"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, BesideCar))
	{
		return false;
	}
	USLTestListener* const Listener = Rig.Listen(SLTags::Event_Crime_Committed);
	Rig.Enter();
	Rig.Exit();
	TestEqual(TEXT("Eigenes Auto: keine Tat"), Listener->Crimes.Num(), 0);

	Rig.GetCar().GetSeats()->SetForeign(true);
	Rig.PlaceCharacter(Rig.GetStandCm());
	Rig.PressInteract();
	Rig.RunUntil(ESLEntryPhase::OpenDoor);
	const FSLEntryTestRig::FReading Open = Rig.RunUntil(ESLEntryPhase::Sit);
	AddTime(Log, TEXT("Fremdes Auto oeffnen"), Open.Seconds, ForceOpenSec);
	Rig.RunUntil(ESLEntryPhase::Seated);
	TestTrue(TEXT("Fremdes Auto: Spieler steuert das Auto"), Rig.IsDriving());
	if (TestEqual(TEXT("Fremdes Auto: eine Tat"), Listener->Crimes.Num(), 1))
	{
		const FSLCrimeEvent& Crime = Listener->Crimes[0];
		TestEqual(TEXT("Schwere"), Crime.Severity, Severity);
		TestTrue(TEXT("Art der Tat"), Crime.Type == SLTags::Crime_VehicleTheft);
		TestTrue(TEXT("Taeter ist die Figur"), Crime.Suspect == &Rig.GetCharacter());
		TestTrue(TEXT("Tat hat eine Nummer"), Crime.Id.IsValid());
	}

	// Aufgebrochen ist aufgebrochen: Das zweite Einsteigen ist keine neue Tat und geht schnell.
	Rig.Exit();
	Rig.PlaceCharacter(Rig.GetStandCm());
	AddTime(Log, TEXT("Zweites Einsteigen"), Rig.Enter().Seconds, EnterSec);
	TestEqual(TEXT("Zweites Einsteigen: keine neue Tat"), Listener->Crimes.Num(), 1);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryExitMovingTest, "SL.Vehicle.050.ExitMoving",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryExitMovingTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr double MaxParkedCmPerSec = 5.0;
	FSLMeasureLog Log(*this, Folder, TEXT("ExitMoving"));
	struct FCase
	{
		double Kmh;
		ESLExitKind Kind;
	};
	for (const FCase& Case : { FCase{ 10.0, ESLExitKind::Door }, FCase{ 25.0, ESLExitKind::Jump } })
	{
		const FString Name = FString::Printf(TEXT("%.0f km/h"), Case.Kmh);
		FSLEntryTestRig Rig;
		if (!Rig.Spawn(*this, BesideCar))
		{
			return false;
		}
		TestTrue(Name + TEXT(": sitzt am Steuer"), Rig.EnterNow() && Rig.IsDriving());
		TestTrue(Name + TEXT(": Auto erreicht das Tempo"), Rig.DriveTo(Case.Kmh));
		Rig.PressInteract();
		const bool bLeaves = TestTrue(Name + TEXT(": steigt aus"), Rig.GetPhase() == ESLEntryPhase::Exit);
		TestTrue(Name + TEXT(": richtige Art"), bLeaves && Rig.GetEntry()->GetExitKind() == Case.Kind);

		FSLEntryTestRig::FReading Exit = Rig.RunUntil(ESLEntryPhase::None);
		Exit.Seconds += FSLEntryTestRig::FrameSec;
		if (Case.Kind == ESLExitKind::Door)
		{
			AddTime(Log, Name + TEXT(": Aussteigen"), Exit.Seconds, ExitSec);
			AddStep(Log, Name, Exit);
			Rig.Run(1.0);
			TestTrue(Name + TEXT(": Auto bremst ohne Fahrer bis zum Stand"), Rig.GetCar().GetVelocity().Size() < MaxParkedCmPerSec);
		}
		else
		{
			Log.AddRange(Name + TEXT(": Sprung, Sturz und Aufstehen"), Exit.Seconds, TEXT("s"), 0.0, 6.0);
			TestTrue(Name + TEXT(": Auto rollt ohne Fahrer weiter"), FVector::Dist2D(Rig.GetCar().GetActorLocation(), Rig.GetCharacter().GetActorLocation()) > 300.0);
		}
		Rig.Run(0.5);
		Rig.TestOnFoot(*this, *Name);
	}
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryRescueTest, "SL.Vehicle.050.RescueExit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryRescueTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	FSLMeasureLog Log(*this, Folder, TEXT("RescueExit"));
	{
		// Auf dem Dach geht es nur durchs Fenster hinaus.
		FSLEntryTestRig Rig;
		if (!Rig.Spawn(*this, BesideCar))
		{
			return false;
		}
		TestTrue(TEXT("Dach: sitzt am Steuer"), Rig.EnterNow());
		Rig.GetCar().PlaceAt(FVector(0.0, 0.0, 160.0), FRotator(0.0, 0.0, 180.0));
		Rig.Run(2.0);
		const FSLEntryTestRig::FReading Exit = Rig.Exit();
		AddTime(Log, TEXT("Dach: Ausstieg durchs Fenster"), Exit.Seconds, ClimbSec);
		AddStep(Log, TEXT("Dach"), Exit);
		Rig.TestOnFoot(*this, TEXT("Dach"));

		Rig.PressInteract();
		TestTrue(TEXT("Dach: niemand steigt in ein liegendes Auto ein"), Rig.GetPhase() == ESLEntryPhase::None);
	}

	// Auf einer schmalen Brücke bleibt nur das eigene Dach.
	FSLVehicleTestRig Road(1.0 / FSLEntryTestRig::FrameSec);
	Road.AddBlock(FVector(0.0, 0.0, -50.0), FRotator::ZeroRotator, FVector(245.0, 95.0, 50.0));
	ASLVehicle* const Car = Road.SpawnVehicle(*this);
	ASLCharacter* const Character = Road.GetWorld().SpawnActor<ASLCharacter>(FVector(0.0, 0.0, 400.0), FRotator::ZeroRotator);
	if (Car == nullptr || !TestNotNull(TEXT("Bruecke: Figur"), Character))
	{
		return false;
	}
	Character->DispatchBeginPlay();
	USLVehicleEntryComponent& Entry = USLVehicleEntryComponent::FindOrAdd(*Character);
	TestTrue(TEXT("Bruecke: sitzt im Auto"), Entry.EnterNow(*Car));
	Road.Run(0.2);
	TestTrue(TEXT("Bruecke: steigt aus"), Entry.Exit());
	Road.Run(ClimbSec + 0.5);
	TestTrue(TEXT("Bruecke: ist ausgestiegen"), Entry.GetPhase() == ESLEntryPhase::None);
	Log.AddRange(TEXT("Bruecke: Fuesse ueber der Strasse"), Character->GetCharacterMovement()->GetActorFeetLocation().Z, TEXT("cm"), 100.0, 200.0);
	return !HasAnyErrors();
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSLEntryEnduranceTest, "SL.Vehicle.050.Endurance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSLEntryEnduranceTest::RunTest(const FString& Parameters)
{
	using namespace SLVehicleEntryTests;

	constexpr int32 CycleCount = 50;
	constexpr double BudgetMs = 0.10;
	FSLMeasureLog Log(*this, Folder, TEXT("Endurance"));
	FSLEntryTestRig Rig;
	if (!Rig.Spawn(*this, BesideCar))
	{
		return false;
	}
	Rig.PlaceCharacter(Rig.GetStandCm());
	int32 EnterCount = 0;
	int32 ExitCount = 0;
	FSLEntryTestRig::FReading Longest;
	for (int32 Cycle = 0; Cycle < CycleCount; ++Cycle)
	{
		// Ohne Umstellen: Die Figur beginnt dort, wo sie zuletzt ausgestiegen ist.
		const FSLEntryTestRig::FReading Enter = Rig.Enter();
		EnterCount += Rig.IsDriving() ? 1 : 0;
		const FSLEntryTestRig::FReading Exit = Rig.Exit();
		ExitCount += Rig.GetPhase() == ESLEntryPhase::None && !Rig.IsDriving() ? 1 : 0;
		Longest.Seconds = FMath::Max3(Longest.Seconds, Enter.Seconds, Exit.Seconds);
		Longest.MaxStepCm = FMath::Max3(Longest.MaxStepCm, Enter.MaxStepCm, Exit.MaxStepCm);
	}
	TestEqual(TEXT("Einstiege"), EnterCount, CycleCount);
	TestEqual(TEXT("Ausstiege"), ExitCount, CycleCount);
	Log.AddRange(TEXT("Laengster Ablauf"), Longest.Seconds, TEXT("s"), 0.0, EnterSec + ToleranceSec);
	AddStep(Log, TEXT("50 Durchgaenge"), Longest);
	Rig.TestOnFoot(*this, TEXT("50 Durchgaenge"));

	// Budget: Rechenzeit der Komponente am Steuer, dort läuft sie die ganze Fahrt.
	constexpr int32 SampleCount = 1000;
	Rig.EnterNow();
	USLVehicleEntryComponent& Entry = *Rig.GetEntry();
	const double StartSec = FPlatformTime::Seconds();
	for (int32 Sample = 0; Sample < SampleCount; ++Sample)
	{
		Entry.TickComponent(static_cast<float>(FSLEntryTestRig::FrameSec), LEVELTICK_All, nullptr);
	}
	Log.AddRange(TEXT("Rechenzeit am Steuer"), (FPlatformTime::Seconds() - StartSec) * 1000.0 / SampleCount, TEXT("ms"), 0.0, BudgetMs);
	TestTrue(TEXT("Auto faehrt danach noch"), Rig.DriveTo(20.0));
	return !HasAnyErrors();
}

#endif // WITH_DEV_AUTOMATION_TESTS
