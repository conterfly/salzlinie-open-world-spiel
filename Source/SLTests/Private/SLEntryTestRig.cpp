#include "SLEntryTestRig.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Input/SLInputTags.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "SLCharacter.h"
#include "SLEventBus.h"
#include "SLMovementSettings.h"
#include "SLPlayerController.h"
#include "SLSeatLayout.h"
#include "SLTestListener.h"
#include "SLVehicle.h"
#include "SLVehicleEntryComponent.h"
#include "SLVehicleSeatComponent.h"

namespace
{
	/** Höchster Abstand der Hand zum Türgriff (Modul 050, Messwerte) */
	constexpr double MaxGripGapCm = 2.0;

	/** Spalt unter der Kapsel beim Aufstellen. */
	constexpr double DropCm = 3.0;
	constexpr double LandSec = 0.3;
}

FSLEntryTestRig::FSLEntryTestRig(double LengthM)
	: Road(1.0 / FrameSec)
	, Player(Road.GetGame())
{
	Road.AddRoad(LengthM);
}

bool FSLEntryTestRig::Spawn(FAutomationTestBase& Test, const FVector& FeetCm)
{
	Car = Road.SpawnVehicle(Test);
	if (Car == nullptr)
	{
		return false;
	}
	if (Car->GetSeats()->GetLayout().HasAnyFlags(RF_ClassDefaultObject))
	{
		Test.AddError(TEXT("DA_SeatLayout_Sedan fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	Character = Road.GetWorld().SpawnActor<ASLCharacter>(FeetCm + FVector(0.0, 0.0, 95.0), FRotator::ZeroRotator);
	if (!Test.TestNotNull(TEXT("Figur"), Character))
	{
		return false;
	}
	if (Character->GetSettings().HasAnyFlags(RF_ClassDefaultObject))
	{
		Test.AddError(TEXT("DA_Movement_Default fehlt. Editor schliessen und Tools/CreateAssets.ps1 ausfuehren"));
		return false;
	}
	Character->DispatchBeginPlay();
	Player.GetController()->Possess(Character);
	ApplyChangedContexts();
	PlaceCharacter(FeetCm);
	return Test.TestTrue(TEXT("Figur steht auf der Strasse"), Character->GetCharacterMovement()->IsMovingOnGround());
}

AActor* FSLEntryTestRig::AddSideWall(double Side, double GapCm)
{
	const FVector HalfSize(400.0, 20.0, 150.0);
	const double SideCm = FMath::Abs(Car->GetSeats()->GetLayout().Doors[0].HingeCm.Y);
	return Road.AddBlock(FVector(0.0, Side * (SideCm + GapCm + HalfSize.Y), HalfSize.Z), FRotator::ZeroRotator, HalfSize);
}

FVector FSLEntryTestRig::GetStandCm(int32 Door) const
{
	return Car->GetActorTransform().TransformPositionNoScale(Car->GetSeats()->GetLayout().Doors[Door].StandCm);
}

void FSLEntryTestRig::PlaceCharacter(const FVector& FeetCm)
{
	const FVector Center = FeetCm + FVector(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + DropCm);
	const FRotator Look(0.0, (Car->GetActorLocation() - Center).Rotation().Yaw, 0.0);
	Character->SetActorLocationAndRotation(Center, Look, /*bSweep*/ false, nullptr, ETeleportType::TeleportPhysics);
	Player.GetController()->SetControlRotation(Look);
	Run(LandSec);
}

void FSLEntryTestRig::PressInteract()
{
	Player.Press(EKeys::E);
	Tick();
	Player.Release(EKeys::E);
}

void FSLEntryTestRig::Tick(double Forward01)
{
	if (Forward01 != 0.0)
	{
		Player.InjectAxis(SLInputTags::Move, FVector2D(0.0, Forward01));
	}
	Player.Step();
	Road.Tick();
	ApplyChangedContexts();
}

void FSLEntryTestRig::ApplyChangedContexts()
{
	const APawn* const Pawn = Player.GetController()->GetPawn();
	if (Pawn != LastPawn)
	{
		Player.ApplyContexts();
		LastPawn = Pawn;
	}
}

void FSLEntryTestRig::Run(double Seconds)
{
	for (int32 Frame = FMath::RoundToInt32(Seconds / FrameSec); Frame > 0; --Frame)
	{
		Tick();
	}
}

USLVehicleEntryComponent* FSLEntryTestRig::GetEntry() const
{
	return Character->FindComponentByClass<USLVehicleEntryComponent>();
}

ESLEntryPhase FSLEntryTestRig::GetPhase() const
{
	const USLVehicleEntryComponent* const Entry = GetEntry();
	return Entry != nullptr ? Entry->GetPhase() : ESLEntryPhase::None;
}

void FSLEntryTestRig::Measure(FReading& Reading, FVector& LastCm) const
{
	const FVector LocationCm = Car->GetActorTransform().InverseTransformPositionNoScale(Character->GetActorLocation());
	Reading.MaxStepCm = FMath::Max(Reading.MaxStepCm, FVector::Dist(LocationCm, LastCm));
	LastCm = LocationCm;

	const USLVehicleEntryComponent* const Entry = GetEntry();
	if (Entry == nullptr)
	{
		return;
	}
	if (Reading.Phases.IsEmpty() || Reading.Phases.Last() != Entry->GetPhase())
	{
		Reading.Phases.Add(Entry->GetPhase());
	}
	if (Entry->IsHandOnDoor())
	{
		const USLVehicleSeatComponent& Seats = *Car->GetSeats();
		const FSLDoorSpec& Door = Seats.GetLayout().Doors[Entry->GetDoor()];
		const FVector Handle = Car->GetActorTransform().TransformPositionNoScale(Door.Turn(Door.HandleCm, Seats.GetDoorDeg(Entry->GetDoor())));
		const double GapCm = FVector::Dist(Handle, Character->GetHandLocation(Entry->GetDoorHand()));
		++Reading.GripCount;
		Reading.CloseGripCount += GapCm <= MaxGripGapCm ? 1 : 0;
		Reading.MaxGripCm = FMath::Max(Reading.MaxGripCm, GapCm);
	}
}

FSLEntryTestRig::FReading FSLEntryTestRig::RunUntil(ESLEntryPhase Phase, double MaxSec)
{
	FReading Reading;
	FVector LastCm = Car->GetActorTransform().InverseTransformPositionNoScale(Character->GetActorLocation());
	while (GetPhase() != Phase && Reading.Seconds < MaxSec)
	{
		Tick();
		Reading.Seconds += FrameSec;
		Measure(Reading, LastCm);
	}
	return Reading;
}

FSLEntryTestRig::FReading FSLEntryTestRig::Enter()
{
	PressInteract();
	FReading Reading = RunUntil(ESLEntryPhase::Seated);
	Reading.Seconds += FrameSec;
	return Reading;
}

FSLEntryTestRig::FReading FSLEntryTestRig::Exit()
{
	PressInteract();
	FReading Reading = RunUntil(ESLEntryPhase::None);
	Reading.Seconds += FrameSec;
	return Reading;
}

bool FSLEntryTestRig::EnterNow()
{
	const bool bEntered = USLVehicleEntryComponent::FindOrAdd(*Character).EnterNow(*Car);
	ApplyChangedContexts();
	return bEntered;
}

bool FSLEntryTestRig::DriveTo(double Kmh)
{
	constexpr double MaxSec = 20.0;
	Player.Press(EKeys::W);
	double Seconds = 0.0;
	while (FSLVehicleTestRig::GetSpeedKmh(*Car) < Kmh && Seconds < MaxSec)
	{
		Tick();
		Seconds += FrameSec;
	}
	Player.Release(EKeys::W);
	return Seconds < MaxSec;
}

USLTestListener* FSLEntryTestRig::Listen(const FGameplayTag& Tag)
{
	USLTestListener* const Listener = NewObject<USLTestListener>();
	Listeners.Emplace(Listener);
	USLEventBus::Get(Character)->Subscribe(Tag, FSLEventDelegate::CreateUObject(Listener, &USLTestListener::OnEvent));
	return Listener;
}

double FSLEntryTestRig::GetSeatGapCm() const
{
	const FVector Seat = Car->GetActorTransform().TransformPositionNoScale(Car->GetSeats()->GetHipsCm(USLSeatLayout::DriverSeat));
	return FVector::Dist(Seat, Character->GetHipsLocation());
}

bool FSLEntryTestRig::IsDriving() const
{
	return Player.GetController()->GetPawn() == Car;
}

bool FSLEntryTestRig::TestOnFoot(FAutomationTestBase& Test, const TCHAR* What) const
{
	const FVector LocalCm = Car->GetActorTransform().InverseTransformPositionNoScale(Character->GetActorLocation());
	const FBox Hull(FVector(-240.0, -92.0, -10.0), FVector(240.0, 92.0, 145.0));
	const bool bControlled = Test.TestTrue(FString::Printf(TEXT("%s: Spieler steuert die Figur"), What), Player.GetController()->GetPawn() == Character);
	const bool bFree = Test.TestTrue(FString::Printf(TEXT("%s: Figur haengt nicht mehr am Auto"), What), Character->GetAttachParentActor() == nullptr);
	const bool bOutside = Test.TestFalse(FString::Printf(TEXT("%s: Figur steckt im Auto"), What), Hull.IsInsideOrOn(LocalCm));
	const bool bStands = Test.TestTrue(FString::Printf(TEXT("%s: Figur steht"), What), Character->GetCharacterMovement()->IsMovingOnGround());
	return bControlled && bFree && bOutside && bStands;
}
