#include "SLVehicleSeatComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "SLSeatLayout.h"

namespace
{
	/** So schnell fällt eine losgelassene Tür zu. */
	constexpr double ShutDegPerSec = 160.0;
}

USLVehicleSeatComponent::USLVehicleSeatComponent()
{
	// Tick, weil eine losgelassene Tür von selbst zufällt. Er läuft nur so lange.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	Layout = GetDefault<USLSeatLayout>();
}

void USLVehicleSeatComponent::Setup(const USLSeatLayout& NewLayout, const USkeletalMeshComponent* NewMesh)
{
	Layout = &NewLayout;
	Mesh = NewMesh;
	Doors.Reset();
	Doors.SetNum(Layout->Doors.Num());
	Occupants.SetNum(Layout->Seats.Num());
}

FVector USLVehicleSeatComponent::GetSocketCm(FName Socket, const FVector& Fallback) const
{
	if (Mesh == nullptr || Socket.IsNone() || !Mesh->DoesSocketExist(Socket))
	{
		return Fallback;
	}
	return GetOwner()->GetActorTransform().InverseTransformPosition(Mesh->GetSocketLocation(Socket));
}

FVector USLVehicleSeatComponent::GetHandleCm(int32 Door) const
{
	const FSLDoorSpec& Spec = Layout->Doors[Door];
	const FVector Handle = GetSocketCm(Spec.HandleSocket, Spec.HandleCm);

	// Der Socket hängt an der Tür. Steht sie offen, zurückdrehen.
	return Handle == Spec.HandleCm ? Handle : Spec.Turn(Handle, -Doors[Door].AngleDeg);
}

FVector USLVehicleSeatComponent::GetHipsCm(int32 Seat) const
{
	return GetSocketCm(Layout->Seats[Seat].SeatSocket, Layout->Seats[Seat].HipsCm);
}

FVector USLVehicleSeatComponent::GetFeetCm(int32 Seat) const
{
	return Layout->Seats[Seat].FeetCm;
}

FTransform USLVehicleSeatComponent::GetSteeringWheelCm() const
{
	const double RadiusCm = Layout->SteeringRadiusCm;
	const FVector Left = GetSocketCm(Layout->LeftHandSocket, Layout->SteeringCm - FVector(0.0, RadiusCm, 0.0));
	const FVector Right = GetSocketCm(Layout->RightHandSocket, Layout->SteeringCm + FVector(0.0, RadiusCm, 0.0));
	return FTransform(FRotator(-Layout->SteeringTiltDeg, 0.0, 0.0), (Left + Right) / 2.0, FVector::OneVector);
}

FVector USLVehicleSeatComponent::GetSteeringHandCm(int32 Side, double WheelDeg) const
{
	const FTransform Wheel = GetSteeringWheelCm();
	const double RadiusCm = Layout->SteeringRadiusCm;
	const double TurnDeg = FMath::Clamp<double>(WheelDeg, -Layout->HandTurnDeg, Layout->HandTurnDeg);

	// Nach rechts gelenkt sinkt die rechte Hand.
	const FVector2D Rim = FVector2D(Side == 0 ? -RadiusCm : RadiusCm, 0.0).GetRotated(-TurnDeg);
	return Wheel.TransformPositionNoScale(FVector(0.0, Rim.X, Rim.Y));
}

float USLVehicleSeatComponent::GetDoorDeg(int32 Door) const
{
	return Doors.IsValidIndex(Door) ? static_cast<float>(Doors[Door].AngleDeg) : 0.0f;
}

void USLVehicleSeatComponent::SetDoorDeg(int32 Door, double AngleDeg)
{
	FDoor& State = Doors[Door];
	State.bShutting = false;
	if (State.AngleDeg != AngleDeg)
	{
		State.AngleDeg = AngleDeg;
		OnDoorMoved.Broadcast(Door, AngleDeg);
	}
}

void USLVehicleSeatComponent::ShutDoor(int32 Door)
{
	if (Doors[Door].AngleDeg > 0.0)
	{
		Doors[Door].bShutting = true;
		SetComponentTickEnabled(true);
	}
}

void USLVehicleSeatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	bool bMoving = false;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		if (Doors[Index].bShutting)
		{
			SetDoorDeg(Index, FMath::Max(Doors[Index].AngleDeg - ShutDegPerSec * DeltaTime, 0.0));
			Doors[Index].bShutting = Doors[Index].AngleDeg > 0.0;
			bMoving |= Doors[Index].bShutting;
		}
	}
	SetComponentTickEnabled(bMoving);
}

AActor* USLVehicleSeatComponent::GetOccupant(int32 Seat) const
{
	return Occupants.IsValidIndex(Seat) ? Occupants[Seat].Get() : nullptr;
}

bool USLVehicleSeatComponent::Occupy(int32 Seat, AActor& Occupant)
{
	const AActor* const Current = GetOccupant(Seat);
	if (!Occupants.IsValidIndex(Seat) || (Current != nullptr && Current != &Occupant))
	{
		return false;
	}
	Occupants[Seat] = &Occupant;
	return true;
}

void USLVehicleSeatComponent::Vacate(const AActor& Occupant)
{
	for (TWeakObjectPtr<AActor>& Seated : Occupants)
	{
		if (Seated.Get() == &Occupant)
		{
			Seated.Reset();
		}
	}
}

void USLVehicleSeatComponent::SetForeign(bool bNewForeign)
{
	bForeign = bNewForeign;
	bForced = false;
}
