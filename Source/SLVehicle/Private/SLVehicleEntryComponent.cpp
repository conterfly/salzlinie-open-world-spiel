#include "SLVehicleEntryComponent.h"

#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/SLPosable.h"
#include "Perf/SLTimingScope.h"
#include "Save/SLSaveSubsystem.h"
#include "SLEntryAnimation.h"
#include "SLEntryPoses.h"
#include "SLEntrySpace.h"
#include "SLEventBus.h"
#include "SLEventPayloads.h"
#include "SLGameplayTags.h"
#include "SLLog.h"
#include "SLSeatLayout.h"
#include "SLTypes.h"
#include "SLVehicle.h"
#include "SLVehicleCsv.h"
#include "SLVehicleHull.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleUnits.h"
#include "SLWorldClockSubsystem.h"

namespace
{
#if ENABLE_DRAW_DEBUG
	TAutoConsoleVariable<bool> CVarEntryDebug(TEXT("sl.Vehicle.EntryDebug"), false, TEXT("Zeichnet den Weg zur Tuer und den Tuergriff, schreibt jede Phase ins Log"));
#endif

	/** Wer steiler liegt, steigt durchs Fenster aus und lässt niemanden einsteigen. */
	constexpr double MinUpright = 0.5;

	/** So nah kommt die Figur dem Platz vor der Tür, den Rest gleicht sie beim Griff zur Tür aus. */
	constexpr double ArriveCm = 8.0;

	/** So nah gilt eine Ecke des Wegs als erreicht. */
	constexpr double CornerCm = 25.0;

	/** Hängt die Figur so nah vor dem Ziel fest, genügt auch das. */
	constexpr double StuckCm = 25.0;
	constexpr double StuckCmPerSec = 10.0;

	/** Bremsen vor der Tür. Die Figur könnte doppelt so stark. */
	constexpr double BrakeCmPerSec2 = 600.0;
	constexpr double MinWalk01 = 0.15;

	/** Mitte der Kapsel über dem Boden bei stehender Figur, zusätzlich zur halben Höhe. Die Engine lässt diesen Spalt immer. */
	constexpr double FloorGapCm = 2.15;

	/** Anteile beim Aussteigen durch die Tür: Tür auf, aussteigen, Tür zu. */
	constexpr double ExitOpenShare = 0.17;
	constexpr double ExitOutShare = 0.5;

	/** Mit so viel Schwung geht es beim Sprung zur Seite. */
	constexpr double JumpSideCmPerSec = 250.0;

	/** Halber Durchmesser der zusammengerollten Figur. Daraus folgt, wie schnell sie sich überschlägt. */
	constexpr double TumbleRadiusCm = 45.0;
	constexpr double MaxTumbleDegPerSec = 540.0;

	/** Langsamer rollt niemand mehr weiter, dann dreht sich die Figur auf alle viere. */
	constexpr double TumbleEndCmPerSec = 50.0;
	constexpr double SettleDegPerSec = 360.0;
	constexpr double ProneDeg = 90.0;

#if WITH_SL_DEBUG
	/** Dauer der Meldung, solange es kein HUD gibt. */
	constexpr float MessageSec = 2.5f;
#endif

	/** Name des Abschnitts in den Montagen. */
	const FName OpenSection(TEXT("OpenDoor"));
	const FName SitSection(TEXT("Sit"));
	const FName CloseSection(TEXT("CloseDoor"));
	const FName ExitSection(TEXT("Exit"));

	double GetSpeedKmh(const ASLVehicle& Vehicle)
	{
		return Vehicle.GetVelocity().Size() * SLVehicleUnits::KmhPerCmPerSec;
	}

	double GetFeetToCenterCm(const ACharacter& Character)
	{
		return Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + FloorGapCm;
	}
}

/** Alles, was nur während eines Ablaufs gebraucht wird. */
struct FSLEntryMotion
{
	FSLEntryPoses Poses;
	FSLEntryAnimation Animation;

	/** Klettern, vom Auto aus */
	FVector ClimbTarget = FVector::ZeroVector;
	FQuat ClimbUpright = FQuat::Identity;
	double ClimbOut = -1.0;
	bool bToRoof = false;

	/** Sturz, in der Welt */
	FQuat TumbleHeading = FQuat::Identity;
	double RollDeg = 0.0;
};

USLVehicleEntryComponent::USLVehicleEntryComponent()
{
	// Tick, weil sich die Figur in jedem Bild bewegt und am Steuer die Hände dem Lenkrad folgen. Zu Fuß ist er aus.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

USLVehicleEntryComponent& USLVehicleEntryComponent::FindOrAdd(ACharacter& Character)
{
	USLVehicleEntryComponent* Entry = Character.FindComponentByClass<USLVehicleEntryComponent>();
	if (Entry == nullptr)
	{
		Entry = NewObject<USLVehicleEntryComponent>(&Character, NAME_None, RF_Transient);
		Entry->RegisterComponent();
	}
	return *Entry;
}

ACharacter& USLVehicleEntryComponent::GetCharacter() const
{
	return *CastChecked<ACharacter>(GetOwner());
}

USLVehicleSeatComponent& USLVehicleEntryComponent::GetSeats() const
{
	return *Vehicle->GetSeats();
}

const USLSeatLayout& USLVehicleEntryComponent::GetLayout() const
{
	return GetSeats().GetLayout();
}

int32 USLVehicleEntryComponent::GetDoorHand() const
{
	return Motion.IsValid() ? Motion->Poses.GetDoorHand() : 0;
}

bool USLVehicleEntryComponent::IsHandOnDoor() const
{
	return Phase == ESLEntryPhase::OpenDoor && PhaseSec >= FSLEntryPoses::ReachSec && GetSeats().GetDoorDeg(Door) <= FSLEntryPoses::GripUntilDeg;
}

bool USLVehicleEntryComponent::CanEnter(const ASLVehicle& Vehicle, const ACharacter& Character)
{
	const USLVehicleEntryComponent* const Entry = Character.FindComponentByClass<USLVehicleEntryComponent>();
	const USLVehicleSeatComponent& Seats = *Vehicle.GetSeats();
	const USLSeatLayout& Layout = Seats.GetLayout();
	if ((Entry != nullptr && Entry->Phase != ESLEntryPhase::None) || Seats.GetOccupant(USLSeatLayout::DriverSeat) != nullptr || Vehicle.GetController() != nullptr)
	{
		return false;
	}
	if (Vehicle.GetActorUpVector().Z < MinUpright || GetSpeedKmh(Vehicle) > Layout.MaxEnterKmh || !Character.GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}
	FVector Nearest;
	return Vehicle.GetHull()->GetClosestPointOnCollision(Character.GetActorLocation(), Nearest) <= Layout.MaxStartM * SLVehicleUnits::CmPerM;
}

bool USLVehicleEntryComponent::Enter(ASLVehicle& NewVehicle)
{
	ACharacter& Character = GetCharacter();
	if (!CanEnter(NewVehicle, Character))
	{
		return false;
	}
	const FSLEntrySpace Space(NewVehicle, Character);
	const USLSeatLayout& Layout = NewVehicle.GetSeats()->GetLayout();
	for (const int32 Candidate : Layout.GetDoorsFor(USLSeatLayout::DriverSeat))
	{
		const FSLDoorSpec& Spec = Layout.Doors[Candidate];
		FVector Feet;
		if (NewVehicle.GetSeats()->GetOccupant(Spec.SeatIndex) == nullptr
			&& Space.GetDoorSpaceCm(Spec) >= Layout.MinDoorSpaceCm
			&& Space.FindStand(NewVehicle.GetActorTransform().TransformPositionNoScale(Spec.StandCm), Feet)
			&& Space.FindRoute(Feet, Route))
		{
			Claim(NewVehicle, Candidate);
			bStickReleased = false;
			// Erst liest diese Komponente, was der Spieler drückt, dann bewegt sich die Figur.
			Character.GetCharacterMovement()->SetJumpAllowed(false);
			Character.GetCharacterMovement()->AddTickPrerequisiteComponent(this);
			if (AController* const Controller = Character.GetController())
			{
				AddTickPrerequisiteActor(Controller);
			}
			SetTickGroup(TG_PrePhysics);
			BeginPhase(ESLEntryPhase::Approach);
			return true;
		}
	}
	ShowNoRoom();
	return false;
}

bool USLVehicleEntryComponent::EnterNow(ASLVehicle& NewVehicle)
{
	if (Phase != ESLEntryPhase::None || NewVehicle.GetSeats()->GetOccupant(USLSeatLayout::DriverSeat) != nullptr || NewVehicle.GetController() != nullptr)
	{
		return false;
	}
	const int32 FirstDoor = NewVehicle.GetSeats()->GetLayout().GetDoorsFor(USLSeatLayout::DriverSeat)[0];
	Claim(NewVehicle, FirstDoor);
	TakeOver(0.0, NewVehicle.GetActorTransform().TransformPositionNoScale(GetLayout().Doors[Door].StandCm));
	Board();
	BeginSeated();
	return true;
}

void USLVehicleEntryComponent::Claim(ASLVehicle& NewVehicle, int32 NewDoor)
{
	Vehicle = &NewVehicle;
	Door = NewDoor;
	Motion = MakeShared<FSLEntryMotion>();
	bLeaving = false;
	bDrove = false;
	StartLocation = NewVehicle.GetActorLocation();
	Driver = GetCharacter().GetController();
	GetSeats().Occupy(USLSeatLayout::DriverSeat, GetCharacter());
	GetSeats().Occupy(GetLayout().Doors[Door].SeatIndex, GetCharacter());
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		DamageHandle = Bus->Subscribe(SLTags::Event_Damage_Applied, FSLEventDelegate::CreateUObject(this, &USLVehicleEntryComponent::HandleDamage));
	}
	SetComponentTickEnabled(true);
}

void USLVehicleEntryComponent::TakeOver(double DoorLimitDeg, const FVector& StandFeet)
{
	ACharacter& Character = GetCharacter();
	UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
	Movement.RemoveTickPrerequisiteComponent(this);
	if (AController* const Controller = Character.GetController())
	{
		RemoveTickPrerequisiteActor(Controller);
	}
	Movement.SetJumpAllowed(false);
	Movement.StopMovementImmediately();
	Movement.SetComponentTickEnabled(false);
	Character.GetCapsuleComponent()->IgnoreActorWhenMoving(Vehicle.Get(), true);
	SetTickGroup(TG_PostPhysics);

	const FTransform& Car = Vehicle->GetActorTransform();
	const FVector StandCenter = StandFeet + FVector(0.0, 0.0, GetFeetToCenterCm(Character));
	Motion->Poses.Setup(GetSeats(), Door, DoorLimitDeg, Car.InverseTransformPositionNoScale(StandCenter));
}

void USLVehicleEntryComponent::Board()
{
	if (!bBoarded)
	{
		ACharacter& Character = GetCharacter();
		Character.GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Character.AttachToActor(Vehicle.Get(), FAttachmentTransformRules::KeepWorldTransform);
		bBoarded = true;
	}
}

void USLVehicleEntryComponent::Unboard()
{
	if (bBoarded)
	{
		ACharacter& Character = GetCharacter();
		Character.DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		Character.GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		bBoarded = false;
	}
}

void USLVehicleEntryComponent::Release()
{
	ACharacter& Character = GetCharacter();
	Unboard();
	if (Motion.IsValid())
	{
		Motion->Animation.Stop(Character);
		Motion.Reset();
	}
	UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
	Movement.RemoveTickPrerequisiteComponent(this);
	if (AController* const Controller = Driver.Get())
	{
		RemoveTickPrerequisiteActor(Controller);
	}
	Movement.SetJumpAllowed(true);
	Movement.SetComponentTickEnabled(true);
	if (Movement.MovementMode == MOVE_Flying)
	{
		Movement.SetMovementMode(MOVE_Falling);
	}
	if (ISLPosable* const Body = Cast<ISLPosable>(&Character))
	{
		Body->ClearBodyPose();
	}
	if (ASLVehicle* const Car = Vehicle.Get())
	{
		Character.GetCapsuleComponent()->IgnoreActorWhenMoving(Car, false);
		GetSeats().Vacate(Character);
		GetSeats().ShutDoor(Door);
		Car->SetControlsLocked(false);
	}
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->Unsubscribe(DamageHandle);
	}
	Vehicle.Reset();
	Route.Reset();
	Phase = ESLEntryPhase::None;
	SetComponentTickEnabled(false);
	UpdateSaveLock();
}

void USLVehicleEntryComponent::LeaveNow()
{
	if (Phase == ESLEntryPhase::None)
	{
		return;
	}
	ASLVehicle* const Car = Vehicle.Get();
	AController* const Controller = bDrove && Car != nullptr ? Car->GetController() : nullptr;
	Release();
	if (Controller != nullptr)
	{
		Possess(*Controller, GetCharacter());
		SendVehicleEvent(SLTags::Event_Vehicle_Exited, *Car);
	}
}

void USLVehicleEntryComponent::UpdateSaveLock() const
{
	USLSaveSubsystem* const Save = USLSaveSubsystem::Get(this);
	const bool bPlayer = GetCharacter().IsPlayerControlled() || (Driver.IsValid() && Driver->IsPlayerController());
	if (Save == nullptr)
	{
		return;
	}
	if (bPlayer && Phase != ESLEntryPhase::None && Phase != ESLEntryPhase::Seated)
	{
		Save->AddLock(ESLSaveLock::VehicleEntry, *this);
	}
	else
	{
		Save->RemoveLock(ESLSaveLock::VehicleEntry, *this);
	}
}

void USLVehicleEntryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Phase != ESLEntryPhase::None)
	{
		Release();
	}
	Super::EndPlay(EndPlayReason);
}

void USLVehicleEntryComponent::BeginPhase(ESLEntryPhase NewPhase)
{
	Phase = NewPhase;
	PhaseSec = 0.0;
	ExitStage = EExitStage::Move;
	UpdateSaveLock();

	const USLSeatLayout& Layout = GetLayout();
	ACharacter& Character = GetCharacter();
	const bool bLeft = Layout.Doors[Door].GetSide() < 0.0;
	UAnimMontage* const EnterMontage = bLeft ? Layout.EnterLeft.Get() : Layout.EnterRight.Get();
	UAnimMontage* const ExitMontage = bLeft ? Layout.ExitLeft.Get() : Layout.ExitRight.Get();
	switch (Phase)
	{
	case ESLEntryPhase::OpenDoor:
		Motion->Animation.Play(Character, EnterMontage, OpenSection, OpenSec);
		break;
	case ESLEntryPhase::Sit:
		Motion->Animation.Play(Character, EnterMontage, SitSection, Layout.SitSec);
		break;
	case ESLEntryPhase::CloseDoor:
		Motion->Animation.Play(Character, EnterMontage, CloseSection, Layout.CloseSec);
		break;
	case ESLEntryPhase::Seated:
		// Läuft als Schleife im eigenen Tempo weiter.
		Motion->Animation.Play(Character, Layout.DriveIdle, NAME_None, Layout.DriveIdle != nullptr ? Layout.DriveIdle->GetPlayLength() : 1.0);
		break;
	case ESLEntryPhase::Exit:
		Motion->Animation.Play(Character, ExitKind == ESLExitKind::Door ? ExitMontage : nullptr, ExitSection, Layout.ExitSec);
		break;
	default:
		break;
	}
	// Mit Root Motion führt die Engine die Figur, sonst dieser Code.
	if (Phase != ESLEntryPhase::Approach)
	{
		UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
		Movement.SetComponentTickEnabled(Motion->Animation.MovesRoot());
		if (Motion->Animation.MovesRoot())
		{
			// Im Gehen ließe die Engine den Weg nach unten auf den Sitz weg.
			Movement.SetMovementMode(MOVE_Flying);
		}
	}
#if ENABLE_DRAW_DEBUG
	if (CVarEntryDebug.GetValueOnGameThread())
	{
		UE_LOG(LogSLVehicle, Display, TEXT("%s: Phase %s, Tuer %d"), *Character.GetName(), *UEnum::GetValueAsString(Phase), Door);
	}
#endif
}

void USLVehicleEntryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	SL_TIMING_SCOPE(SLVehicle, Entry, Gameplay);
	if (Phase == ESLEntryPhase::None || DeltaTime <= 0.0f)
	{
		return;
	}
	PhaseSec += DeltaTime;
	if (CheckEnd())
	{
		return;
	}
	switch (Phase)
	{
	case ESLEntryPhase::Approach:
		TickApproach();
		break;
	case ESLEntryPhase::OpenDoor:
		TickOpen(DeltaTime);
		break;
	case ESLEntryPhase::Seated:
		Apply(Motion->Poses.Drive(Vehicle->GetSteeringWheelDeg()), DeltaTime);
		break;
	case ESLEntryPhase::Exit:
		TickExit(DeltaTime);
		break;
	default:
		TickMove(DeltaTime);
		break;
	}
}

bool USLVehicleEntryComponent::CheckEnd()
{
	if (Phase == ESLEntryPhase::Exit && ExitStage != EExitStage::Move)
	{
		// Beim Sturz spielt das Auto keine Rolle mehr, und die Zeit prüft TickTumble.
		return false;
	}
	if (!Vehicle.IsValid())
	{
		AController* const Controller = Driver.Get();
		Release();
		if (Controller != nullptr && Controller->GetPawn() == nullptr)
		{
			Possess(*Controller, GetCharacter());
		}
		return true;
	}
	if (Phase == ESLEntryPhase::Seated || PhaseSec <= GetLayout().PhaseLimitSec)
	{
		return false;
	}
	UE_LOG(LogSLVehicle, Warning, TEXT("%s: Phase %s dauert zu lange, Abbruch"), *GetOwner()->GetName(), *UEnum::GetValueAsString(Phase));
	const bool bNeverArrived = Phase == ESLEntryPhase::Approach;
	if (Phase == ESLEntryPhase::Exit)
	{
		FinishExit();
	}
	else
	{
		Abort();
	}
	if (bNeverArrived)
	{
		ShowNoRoom();
	}
	return true;
}

bool USLVehicleEntryComponent::HasMoved() const
{
	return FVector::Dist(Vehicle->GetActorLocation(), StartLocation) > GetLayout().MaxRollCm || GetSpeedKmh(*Vehicle) > GetLayout().MaxEnterKmh;
}

void USLVehicleEntryComponent::TickApproach()
{
	ACharacter& Character = GetCharacter();
	const FVector Stick = Character.ConsumeMovementInputVector();
	bStickReleased |= Stick.IsNearlyZero();
	if (HasMoved() || (bStickReleased && !Stick.IsNearlyZero()))
	{
		Abort();
		Character.AddMovementInput(Stick);
		return;
	}

	const FVector Location = Character.GetActorLocation();
	while (Route.Num() > 1 && FVector::Dist2D(Location, Route[0]) < CornerCm)
	{
		Route.RemoveAt(0);
	}
	double RemainingCm = FVector::Dist2D(Location, Route[0]);
	const double SpeedCmPerSec = Character.GetVelocity().Size2D();
	const bool bStuckNearby = RemainingCm < StuckCm && SpeedCmPerSec < StuckCmPerSec && PhaseSec > FSLEntryPoses::ReachSec;
	if (Route.Num() == 1 && (RemainingCm < ArriveCm || bStuckNearby))
	{
		BeginOpen();
		return;
	}
	for (int32 Index = 1; Index < Route.Num(); ++Index)
	{
		RemainingCm += FVector::Dist2D(Route[Index - 1], Route[Index]);
	}
	const double WantedCmPerSec = FMath::Sqrt(2.0 * BrakeCmPerSec2 * RemainingCm);
	const double Share01 = FMath::Clamp(WantedCmPerSec / FMath::Max(Character.GetCharacterMovement()->GetMaxSpeed(), 1.0f), MinWalk01, 1.0);
	Character.AddMovementInput((Route[0] - Location).GetSafeNormal2D(), static_cast<float>(Share01), /*bForce*/ true);

#if ENABLE_DRAW_DEBUG
	if (CVarEntryDebug.GetValueOnGameThread())
	{
		FVector Last = Location;
		for (const FVector& Point : Route)
		{
			DrawDebugLine(GetWorld(), Last, Point + FVector(0.0, 0.0, 50.0), FColor::Green);
			Last = Point + FVector(0.0, 0.0, 50.0);
		}
	}
#endif
}

void USLVehicleEntryComponent::BeginOpen()
{
	// Seit dem Start kann sich etwas neben die Tür gestellt haben.
	ACharacter& Character = GetCharacter();
	const FSLEntrySpace Space(*Vehicle, Character);
	const FSLDoorSpec& Spec = GetLayout().Doors[Door];
	const double SpaceCm = Space.GetDoorSpaceCm(Spec);
	if (SpaceCm < GetLayout().MinDoorSpaceCm)
	{
		Abort();
		ShowNoRoom();
		return;
	}
	TakeOver(Space.GetDoorLimitDeg(Spec, SpaceCm), Route.Last());
	const FTransform& Car = Vehicle->GetActorTransform();
	Motion->Poses.StartFrom(Car.InverseTransformPositionNoScale(Character.GetActorLocation()), Character.GetActorRotation().Yaw - Car.Rotator().Yaw);

	const FVector Handle = Car.TransformPositionNoScale(GetSeats().GetHandleCm(Door));
	const FVector Seat = Car.TransformPositionNoScale(GetSeats().GetHipsCm(Spec.SeatIndex) - FVector(0.0, 0.0, GetFeetToCenterCm(Character)));
	FSLEntryAnimation::SetTargets(Character, FTransform(Car.GetRotation(), Handle), FTransform(Car.GetRotation(), Seat));
	OpenSec = GetSeats().IsLocked() ? GetLayout().ForceOpenSec : GetLayout().OpenSec;
	BeginPhase(ESLEntryPhase::OpenDoor);
}

void USLVehicleEntryComponent::TickOpen(double DeltaTime)
{
	if (HasMoved())
	{
		Abort();
		return;
	}
	Apply(Motion->Poses.Open(PhaseSec, OpenSec), DeltaTime);
#if ENABLE_DRAW_DEBUG
	if (CVarEntryDebug.GetValueOnGameThread())
	{
		const FVector Handle = GetLayout().Doors[Door].Turn(GetSeats().GetHandleCm(Door), GetSeats().GetDoorDeg(Door));
		DrawDebugPoint(GetWorld(), Vehicle->GetActorTransform().TransformPositionNoScale(Handle), 12.0f, IsHandOnDoor() ? FColor::Green : FColor::Yellow);
	}
#endif
	if (PhaseSec < OpenSec)
	{
		return;
	}
	if (GetSeats().IsLocked())
	{
		GetSeats().ForceOpen();
		SendTheft();
	}
	const double RestSec = PhaseSec - OpenSec;
	Board();
	BeginPhase(ESLEntryPhase::Sit);
	PhaseSec = RestSec;
}

void USLVehicleEntryComponent::TickMove(double DeltaTime)
{
	const USLSeatLayout& Layout = GetLayout();
	if (Phase == ESLEntryPhase::Sit && HasMoved())
	{
		Abort();
		return;
	}
	const FSLEntryPoses& Poses = Motion->Poses;
	const double DurationSec = Phase == ESLEntryPhase::Sit ? Layout.SitSec : Phase == ESLEntryPhase::CloseDoor ? Layout.CloseSec : Layout.SlideSec;
	const double Time01 = FMath::Min(PhaseSec / DurationSec, 1.0);
	Apply(Phase == ESLEntryPhase::Sit ? Poses.Sit(Time01) : Phase == ESLEntryPhase::CloseDoor ? Poses.Close(Time01) : Poses.Slide(bLeaving ? 1.0 - Time01 : Time01), DeltaTime);
	if (PhaseSec < DurationSec)
	{
		return;
	}
	const double RestSec = PhaseSec - DurationSec;
	if (Phase == ESLEntryPhase::Sit)
	{
		BeginPhase(ESLEntryPhase::CloseDoor);
	}
	else if (Phase == ESLEntryPhase::CloseDoor && Layout.Doors[Door].SeatIndex != USLSeatLayout::DriverSeat)
	{
		BeginPhase(ESLEntryPhase::Slide);
	}
	else if (bLeaving)
	{
		BeginPhase(ESLEntryPhase::Exit);
	}
	else
	{
		BeginSeated();
	}
	PhaseSec = RestSec;
}

void USLVehicleEntryComponent::BeginSeated()
{
	ACharacter& Character = GetCharacter();
	GetSeats().SetDoorDeg(Door, 0.0);
	GetSeats().Vacate(Character);
	GetSeats().Occupy(USLSeatLayout::DriverSeat, Character);
	BeginPhase(ESLEntryPhase::Seated);
	Apply(Motion->Poses.Drive(0.0), 0.0);
	bDrove = true;
	Driver = Character.GetController();
	if (Driver.IsValid())
	{
		Possess(*Driver, *Vehicle);
		SendVehicleEvent(SLTags::Event_Vehicle_Entered, *Vehicle);
	}
}

void USLVehicleEntryComponent::Possess(AController& Controller, APawn& Pawn)
{
	// Die Engine dreht den Blick sonst in die Richtung der neuen Figur.
	const FRotator View = Controller.GetControlRotation();
	Controller.Possess(&Pawn);
	Controller.SetControlRotation(View);
}

bool USLVehicleEntryComponent::Exit()
{
	if (Phase != ESLEntryPhase::Seated || !Vehicle.IsValid() || !ChooseExit())
	{
		return false;
	}
	bLeaving = true;
	Vehicle->SetControlsLocked(true);
	const bool bNeedsSlide = ExitKind != ESLExitKind::Climb && GetLayout().Doors[Door].SeatIndex != USLSeatLayout::DriverSeat;
	BeginPhase(bNeedsSlide ? ESLEntryPhase::Slide : ESLEntryPhase::Exit);
	return true;
}

bool USLVehicleEntryComponent::ChooseExit()
{
	const bool bUpright = Vehicle->GetActorUpVector().Z >= MinUpright;
	if (GetSpeedKmh(*Vehicle) > GetLayout().MaxExitKmh)
	{
		// Aus einem rutschenden Wrack oder dicht an einer Wand springt niemand. Langsamer werden hilft.
		ExitKind = ESLExitKind::Jump;
		return bUpright && ChooseDoor(/*bNeedsGround*/ false);
	}
	ExitKind = ESLExitKind::Door;
	if (bUpright && ChooseDoor(/*bNeedsGround*/ true))
	{
		return true;
	}
	ExitKind = ESLExitKind::Climb;
	if (ChooseClimb())
	{
		return true;
	}
	ShowNoRoom();
	return false;
}

bool USLVehicleEntryComponent::ChooseDoor(bool bNeedsGround)
{
	const FSLEntrySpace Space(*Vehicle, GetCharacter());
	const USLSeatLayout& Layout = GetLayout();
	for (const int32 Candidate : Layout.GetDoorsFor(USLSeatLayout::DriverSeat))
	{
		const FSLDoorSpec& Spec = Layout.Doors[Candidate];
		const AActor* const Occupant = GetSeats().GetOccupant(Spec.SeatIndex);
		const double SpaceCm = Space.GetDoorSpaceCm(Spec);
		FVector Feet = Vehicle->GetActorTransform().TransformPositionNoScale(Spec.StandCm);
		if ((Occupant == nullptr || Occupant == GetOwner()) && SpaceCm >= Layout.MinDoorSpaceCm && (!bNeedsGround || Space.FindStand(Feet, Feet)))
		{
			Door = Candidate;
			TakeOver(Space.GetDoorLimitDeg(Spec, SpaceCm), Feet);
			return true;
		}
	}
	return false;
}

bool USLVehicleEntryComponent::ChooseClimb()
{
	FVector Feet;
	double Side = 0.0;
	if (!FSLEntrySpace(*Vehicle, GetCharacter()).FindClimbSpot(Feet, Side))
	{
		return false;
	}
	const FTransform& Car = Vehicle->GetActorTransform();
	const FQuat Upright(FVector::UpVector, FMath::DegreesToRadians(Car.Rotator().Yaw));
	const FVector CarRight = Car.GetRotation().GetRightVector();
	Motion->ClimbTarget = Car.InverseTransformPositionNoScale(Feet + FVector(0.0, 0.0, GetFeetToCenterCm(GetCharacter())));
	Motion->ClimbUpright = Car.InverseTransformRotation(Upright);
	Motion->bToRoof = Side == 0.0;
	if (FMath::Abs(CarRight.Z) > MinUpright)
	{
		// Das Auto liegt auf der Seite, nur ein Fenster zeigt nach oben.
		Motion->ClimbOut = CarRight.Z > 0.0 ? 1.0 : -1.0;
	}
	else
	{
		Motion->ClimbOut = Side != 0.0 && (CarRight | Upright.GetRightVector()) * Side > 0.0 ? 1.0 : -1.0;
	}
	return true;
}

FSLEntryStep USLVehicleEntryComponent::MakeDoorExit(double Time01) const
{
	const FSLEntryPoses& Poses = Motion->Poses;
	if (Time01 < ExitOpenShare)
	{
		return Poses.Close(1.0 - Time01 / ExitOpenShare);
	}
	if (Time01 < ExitOpenShare + ExitOutShare)
	{
		return Poses.Sit(1.0 - (Time01 - ExitOpenShare) / ExitOutShare);
	}
	const double Closed01 = (Time01 - ExitOpenShare - ExitOutShare) / (1.0 - ExitOpenShare - ExitOutShare);
	return Poses.Open(GetLayout().OpenSec * (1.0 - Closed01), GetLayout().OpenSec);
}

void USLVehicleEntryComponent::TickExit(double DeltaTime)
{
	if (ExitStage != EExitStage::Move)
	{
		TickTumble(DeltaTime);
		return;
	}
	const USLSeatLayout& Layout = GetLayout();
	const double DurationSec = ExitKind == ESLExitKind::Door ? Layout.ExitSec : ExitKind == ESLExitKind::Climb ? Layout.ClimbSec : Layout.JumpSec;
	const double Time01 = FMath::Min(PhaseSec / DurationSec, 1.0);
	if (ExitKind == ESLExitKind::Door)
	{
		if (Time01 >= ExitOpenShare + ExitOutShare)
		{
			Unboard();
		}
		Apply(MakeDoorExit(Time01), DeltaTime);
	}
	else if (ExitKind == ESLExitKind::Climb)
	{
		Apply(Motion->Poses.Climb(Time01, Motion->ClimbTarget, Motion->ClimbUpright, Motion->ClimbOut), DeltaTime);
	}
	else
	{
		Apply(Motion->Poses.Jump(Time01), DeltaTime);
	}
	if (PhaseSec < DurationSec)
	{
		return;
	}
	if (ExitKind == ESLExitKind::Jump)
	{
		BeginTumble();
	}
	else
	{
		FinishExit();
	}
}

void USLVehicleEntryComponent::FinishExit()
{
	ACharacter& Character = GetCharacter();
	ASLVehicle& Car = *Vehicle;
	const bool bPlaceOnGround = ExitKind != ESLExitKind::Climb || !Motion->bToRoof;
	const FVector CarVelocity = Car.GetVelocity();
	const FVector Up(0.0, 0.0, GetFeetToCenterCm(Character));
	FVector Feet;
	if (bPlaceOnGround && FSLEntrySpace(Car, Character).FindStand(Character.GetActorLocation() - Up, Feet))
	{
		// Rollt das Auto noch, liegt der Boden inzwischen anders als beim Start.
		Character.SetActorLocation(Feet + Up);
	}
	AController* const Controller = bDrove ? Car.GetController() : nullptr;
	const bool bPark = bDrove;
	Release();
	if (Controller != nullptr)
	{
		Possess(*Controller, Character);
		SendVehicleEvent(SLTags::Event_Vehicle_Exited, Car);
	}
	// Beides zuletzt, denn der Wechsel lässt alle Pedale los und hält die Figur an.
	if (bPark)
	{
		Car.Park();
	}
	Character.GetCharacterMovement()->Velocity = CarVelocity;
}

void USLVehicleEntryComponent::Abort()
{
	const double DonePart01 = Phase == ESLEntryPhase::Sit ? PhaseSec / GetLayout().SitSec : Phase == ESLEntryPhase::CloseDoor ? PhaseSec / GetLayout().CloseSec : 0.0;
	const double Back01 = 1.0 - FMath::Min(DonePart01, 1.0);
	switch (Phase)
	{
	case ESLEntryPhase::Approach:
	case ESLEntryPhase::OpenDoor:
		Release();
		break;
	case ESLEntryPhase::Sit:
	case ESLEntryPhase::CloseDoor:
	{
		// Von genau dieser Stelle rückwärts wieder hinaus, ohne Sprung.
		const double Start01 = Phase == ESLEntryPhase::Sit ? ExitOpenShare + Back01 * ExitOutShare : Back01 * ExitOpenShare;
		ExitKind = ESLExitKind::Door;
		bLeaving = true;
		BeginPhase(ESLEntryPhase::Exit);
		PhaseSec = Start01 * GetLayout().ExitSec;
		break;
	}
	case ESLEntryPhase::Slide:
		if (!bLeaving)
		{
			ExitKind = ESLExitKind::Door;
			bLeaving = true;
			PhaseSec = FMath::Max(GetLayout().SlideSec - PhaseSec, 0.0);
		}
		break;
	default:
		break;
	}
}

void USLVehicleEntryComponent::BeginTumble()
{
	ACharacter& Character = GetCharacter();
	ASLVehicle& Car = *Vehicle;
	const FVector CarVelocity = Car.GetVelocity();
	const double Side = GetLayout().Doors[Door].GetSide();

	Unboard();
	GetSeats().Vacate(Character);
	GetSeats().ShutDoor(Door);
	Car.SetControlsLocked(false);
	if (AController* const Controller = Car.GetController())
	{
		Possess(*Controller, Character);
		// Erst nach dem Wechsel, denn der setzt die Sperre zurück.
		Controller->SetIgnoreMoveInput(true);
		SendVehicleEvent(SLTags::Event_Vehicle_Exited, Car);
	}
	UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
	Movement.SetComponentTickEnabled(true);
	Movement.SetMovementMode(MOVE_Falling);
	Movement.Velocity = CarVelocity + Car.GetActorRightVector() * Side * JumpSideCmPerSec;

	Motion->TumbleHeading = FQuat(FVector::UpVector, FMath::Atan2(CarVelocity.Y, CarVelocity.X));
	Motion->RollDeg = 0.0;
	ExitStage = EExitStage::Tumble;
	PhaseSec = 0.0;
}

void USLVehicleEntryComponent::TickTumble(double DeltaTime)
{
	/** Ab hier löst sich die Haltung beim Aufstehen in die normale Bewegung auf. */
	constexpr double LooseFrom01 = 0.7;
	ACharacter& Character = GetCharacter();
	const USLSeatLayout& Layout = Vehicle.IsValid() ? GetLayout() : *GetDefault<USLSeatLayout>();
	const double SpeedCmPerSec = Character.GetVelocity().Size2D();
	double Curl01 = 1.0;
	double Weight01 = 1.0;
	if (ExitStage == EExitStage::Tumble)
	{
		Motion->RollDeg += FMath::Min(FMath::RadiansToDegrees(SpeedCmPerSec / TumbleRadiusCm), MaxTumbleDegPerSec) * DeltaTime;
		const double PartDeg = FMath::Fmod(Motion->RollDeg, 360.0);
		const bool bSlow = SpeedCmPerSec < TumbleEndCmPerSec && Character.GetCharacterMovement()->IsMovingOnGround();
		if (bSlow || PhaseSec > Layout.PhaseLimitSec)
		{
			// Bis auf alle viere weiterdrehen.
			const double MissingDeg = PartDeg <= ProneDeg ? ProneDeg - PartDeg : ProneDeg + 360.0 - PartDeg;
			const double StepDeg = SettleDegPerSec * DeltaTime;
			Motion->RollDeg += FMath::Min(MissingDeg, StepDeg);
			if (MissingDeg <= StepDeg)
			{
				ExitStage = EExitStage::GetUp;
				PhaseSec = 0.0;
			}
		}
	}
	else
	{
		const double Up01 = FMath::Min(PhaseSec / Layout.GetUpSec, 1.0);
		Curl01 = 1.0 - FMath::SmoothStep(0.0, 1.0, Up01);
		Motion->RollDeg = ProneDeg * Curl01;
		Weight01 = 1.0 - FMath::SmoothStep(LooseFrom01, 1.0, Up01);
		if (Up01 >= 1.0)
		{
			if (AController* const Controller = Character.GetController())
			{
				Controller->SetIgnoreMoveInput(false);
			}
			Release();
			return;
		}
	}
	if (ISLPosable* const Body = Cast<ISLPosable>(&Character))
	{
		const FVector Ground = Character.GetActorLocation() - FVector(0.0, 0.0, GetFeetToCenterCm(Character));
		Body->SetBodyPose(FSLEntryPoses::Tumble(Ground, Motion->TumbleHeading, Motion->RollDeg, Curl01, Weight01));
	}
}

void USLVehicleEntryComponent::Apply(const FSLEntryStep& Step, double DeltaTime)
{
	ACharacter& Character = GetCharacter();
	const FTransform& Car = Vehicle->GetActorTransform();
	GetSeats().SetDoorDeg(Door, Step.DoorDeg);

	const FVector Center = Car.TransformPositionNoScale(Step.Center);
	const double YawDeg = (Car.GetRotation() * FQuat(FVector::UpVector, FMath::DegreesToRadians(Step.YawDeg))).Rotator().Yaw;
	if (!Motion->Animation.MovesRoot())
	{
		// Das Tempo brauchen Kamera und Beine, denn die Bewegung der Figur selbst ruht.
		Character.GetCharacterMovement()->Velocity = DeltaTime > 0.0 ? (Center - Character.GetActorLocation()) / DeltaTime : FVector::ZeroVector;
		Character.SetActorLocationAndRotation(Center, FRotator(0.0, YawDeg, 0.0));
	}

	ISLPosable* const Body = Cast<ISLPosable>(&Character);
	if (Body == nullptr)
	{
		return;
	}
	const double Weight01 = Motion->Animation.IsActive() ? Step.Correct01 : 1.0;
	FSLBodyPose Pose = Step.Pose;
	Pose.Hips01 *= Weight01;
	Pose.Feet01 *= Weight01;
	Pose.Hips = Car.TransformPositionNoScale(Step.Pose.Hips);
	Pose.HipsRotation = Car.GetRotation() * Step.Pose.HipsRotation;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		Pose.Hands[Index] = Car.TransformPositionNoScale(Step.Pose.Hands[Index]);
		Pose.Hands01[Index] *= Weight01;
		Pose.Feet[Index] = Car.TransformPositionNoScale(Step.Pose.Feet[Index]);
	}
	Body->SetBodyPose(Pose);
}

void USLVehicleEntryComponent::HandleDamage(FGameplayTag Tag, const FInstancedStruct& Payload)
{
	const FSLHitInfo* const Hit = Payload.GetPtr<FSLHitInfo>();
	if (Hit != nullptr && Hit->Target == GetOwner())
	{
		Abort();
	}
}

void USLVehicleEntryComponent::SendVehicleEvent(const FGameplayTag& Tag, ASLVehicle& Car) const
{
	// Beide Ereignisse gelten nur für den Spieler, nicht für Passanten im Verkehr.
	USLEventBus* const Bus = USLEventBus::Get(this);
	if (Bus != nullptr && Driver.IsValid() && Driver->IsPlayerController())
	{
		FSLVehiclePayload Payload;
		Payload.Vehicle = &Car;
		Bus->BroadcastStruct(Tag, Payload);
	}
}

void USLVehicleEntryComponent::SendTheft() const
{
	USLEventBus* const Bus = USLEventBus::Get(this);
	if (Bus == nullptr)
	{
		return;
	}
	const USLWorldClockSubsystem* const Clock = GetWorld()->GetSubsystem<USLWorldClockSubsystem>();
	FSLCrimeEvent Crime;
	Crime.Id = FGuid::NewGuid();
	Crime.Type = SLTags::Crime_VehicleTheft;
	Crime.Location = Vehicle->GetActorLocation();
	Crime.GameTime = Clock != nullptr ? Clock->GetTotalGameHours() : 0.0;
	Crime.Severity = GetLayout().TheftLevel;
	Crime.Suspect = GetOwner();
	Bus->BroadcastStruct(SLTags::Event_Crime_Committed, Crime);
}

void USLVehicleEntryComponent::ShowNoRoom() const
{
	const AController* const Controller = Phase == ESLEntryPhase::Seated ? Driver.Get() : GetCharacter().GetController();
	if (Controller == nullptr || !Controller->IsPlayerController())
	{
		return;
	}
	FSLMessagePayload Payload;
	Payload.Text = NSLOCTEXT("SLVehicle", "NoRoom", "Kein Platz");
	if (USLEventBus* const Bus = USLEventBus::Get(this))
	{
		Bus->BroadcastStruct(SLTags::Event_UI_Message, Payload);
	}
#if WITH_SL_DEBUG
	// Solange Modul 097 noch nichts anzeigt.
	if (GEngine != nullptr)
	{
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, MessageSec, FColor::Yellow, Payload.Text.ToString());
	}
#endif
}
