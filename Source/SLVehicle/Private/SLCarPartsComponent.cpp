#include "SLCarPartsComponent.h"
#include "SLCarModel.h"
#include "SLSeatLayout.h"
#include "SLVehicle.h"
#include "SLVehicleMovement.h"
#include "SLVehicleSeatComponent.h"
#include "SLVehicleUnits.h"

namespace
{
	constexpr double LidSec = 0.9;
	constexpr double WindowSec = 2.5;

	double MoveTo01(double Value, bool bUp, double Step)
	{
		return FMath::Clamp(Value + (bUp ? Step : -Step), 0.0, 1.0);
	}
}

USLCarPartsComponent::USLCarPartsComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USLCarPartsComponent::Setup(const USLCarModel& NewModel, const FSLCarBones& NewBones, const USLVehicleSeatComponent& NewSeats, const USLVehicleMovement& NewMovement)
{
	Model = &NewModel;
	Bones = NewBones;
	Seats = &NewSeats;
	Movement = &NewMovement;
	Windows.SetNum(NewSeats.GetLayout().Doors.Num());
}

void USLCarPartsComponent::Step(double DeltaSec)
{
	for (FLid& Lid : Lids)
	{
		Lid.Open01 = MoveTo01(Lid.Open01, Lid.bOpen, DeltaSec / LidSec);
	}
	for (FWindow& Window : Windows)
	{
		Window.Down01 = MoveTo01(Window.Down01, Window.State == ESLCarWindow::Open, DeltaSec / WindowSec);
	}
}

void USLCarPartsComponent::SetLidOpen(ESLCarLid Lid, bool bOpen)
{
	Lids[static_cast<int32>(Lid)].bOpen = bOpen;
}

void USLCarPartsComponent::SetWindow(int32 Door, ESLCarWindow State)
{
	if (!ensureMsgf(Windows.IsValidIndex(Door), TEXT("%s hat keine Scheibe %d"), *GetNameSafe(GetOwner()), Door))
	{
		return;
	}
	if (Windows[Door].State != ESLCarWindow::Broken)
	{
		Windows[Door].State = State;
	}
}

void USLCarPartsComponent::RepairWindows()
{
	for (FWindow& Window : Windows)
	{
		Window = FWindow();
	}
}

void USLCarPartsComponent::AddMove(FName Bone, const FQuat& Turn, const FVector& ShiftCm, bool bHidden, TArray<FSLBoneMove>& OutMoves) const
{
	if (Bone.IsNone())
	{
		return;
	}
	const FQuat ToMesh(FVector::UpVector, FMath::DegreesToRadians(-Model->MeshTurnDeg));
	FSLBoneMove& Move = OutMoves.AddDefaulted_GetRef();
	Move.Bone = Bone;
	Move.Turn = ToMesh * Turn * ToMesh.Inverse();
	Move.ShiftCm = ToMesh.RotateVector(ShiftCm);
	Move.bHidden = bHidden;
}

void USLCarPartsComponent::AddMoves(TArray<FSLBoneMove>& OutMoves) const
{
	const USLSeatLayout& Layout = Seats->GetLayout();
	const FSLVehicleReadout Readout = Movement->GetReadout();
	for (int32 Index = 0; Index < Bones.Wheels.Num() && Index < Readout.Wheels.Num(); ++Index)
	{
		// Rollt das Rad vorwärts, dreht es sich um die Achse nach rechts: oben nach vorn.
		const FSLWheelMotion& Wheel = Readout.Wheels[Index].Motion;
		const FQuat Turn = FQuat(FVector::UpVector, Wheel.SteerRad) * FQuat(FVector::RightVector, Wheel.SpinRad);
		AddMove(Bones.Wheels[Index], Turn, FVector(0.0, 0.0, Wheel.TravelM * SLVehicleUnits::CmPerM), false, OutMoves);
	}
	for (int32 Door = 0; Door < Bones.Doors.Num() && Door < Layout.Doors.Num(); ++Door)
	{
		const double AngleDeg = -Layout.Doors[Door].GetSide() * Seats->GetDoorDeg(Door);
		AddMove(Bones.Doors[Door], FQuat(FVector::UpVector, FMath::DegreesToRadians(AngleDeg)), FVector::ZeroVector, false, OutMoves);
	}
	for (int32 Door = 0; Door < Bones.Windows.Num() && Door < Windows.Num(); ++Door)
	{
		AddMove(Bones.Windows[Door], FQuat::Identity, FVector(0.0, 0.0, -Windows[Door].Down01 * Model->WindowCm), Windows[Door].State == ESLCarWindow::Broken, OutMoves);
	}

	// Um die Achse nach rechts: negativ hebt die Vorderkante, positiv die Hinterkante.
	const double HoodDeg = -Model->HoodDeg * GetLid01(ESLCarLid::Hood);
	const double TrunkDeg = Model->TrunkDeg * GetLid01(ESLCarLid::Trunk);
	AddMove(Bones.Hood, FQuat(FVector::RightVector, FMath::DegreesToRadians(HoodDeg)), FVector::ZeroVector, false, OutMoves);
	AddMove(Bones.Trunk, FQuat(FVector::RightVector, FMath::DegreesToRadians(TrunkDeg)), FVector::ZeroVector, false, OutMoves);
	AddNeedle(Bones.SteeringWheel, CastChecked<ASLVehicle>(GetOwner())->GetSteeringWheelDeg(), OutMoves);
}

void USLCarPartsComponent::AddNeedle(FName Bone, double AngleDeg, TArray<FSLBoneMove>& OutMoves) const
{
	// Vom Fahrer aus gesehen im Uhrzeigersinn, also um die Achse, die von ihm weg zeigt.
	const FVector Away = Seats->GetSteeringWheelCm().GetRotation().GetForwardVector();
	AddMove(Bone, FQuat(Away, FMath::DegreesToRadians(-AngleDeg)), FVector::ZeroVector, false, OutMoves);
}
