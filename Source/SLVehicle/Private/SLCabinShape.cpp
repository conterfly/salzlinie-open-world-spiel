#include "SLCabinShape.h"

#include "SLSeatLayout.h"
#include "SLVehicleHull.h"
#include "SLVehicleSeatComponent.h"

namespace
{
	constexpr double UnitCubeCm = 100.0;
	constexpr double DoorCm = 5.0;
	constexpr double FloorCm = 8.0;
	constexpr double RoofCm = 6.0;
	constexpr double PillarCm = 7.0;

	/** Sitz vom Punkt zwischen den Hüftgelenken aus: Polster darunter, Lehne dahinter. */
	const FBox Cushion(FVector(-22.0, -24.0, -25.0), FVector(28.0, 24.0, -10.0));
	const FBox Backrest(FVector(-34.0, -24.0, -25.0), FVector(-22.0, 24.0, 45.0));

	/** Die Stirnwand steht hinter den Füßen des Fahrers. */
	constexpr double FirewallCm = 12.0;
}

FTransform SLCabinShape::ToCube(const FBox& Box)
{
	return FTransform(FQuat::Identity, Box.GetCenter(), Box.GetSize() / UnitCubeCm);
}

TArray<FBox> SLCabinShape::MakeBody(const USLVehicleHull& Hull, const USLVehicleSeatComponent& Seats, double InnerTrackCm)
{
	const USLSeatLayout& Layout = Seats.GetLayout();
	const TConstArrayView<FBox> Boxes = Hull.GetBoxes();
	const FBox& Lower = Boxes[0];
	const double Narrow = FMath::Min(Lower.Max.Y, InnerTrackCm / 2.0);

	// Türöffnung über alle Türen
	double FrontX = Lower.Min.X;
	double BackX = Lower.Max.X;
	for (const FSLDoorSpec& Door : Layout.Doors)
	{
		FrontX = FMath::Max<double>(FrontX, Door.HingeCm.X);
		BackX = FMath::Min<double>(BackX, Door.HingeCm.X - Door.LengthCm);
	}

	TArray<FBox> Result;
	Result.Add(FBox(FVector(FrontX + FirewallCm, -Narrow, Lower.Min.Z), FVector(Lower.Max.X, Narrow, Lower.Max.Z)));
	Result.Add(FBox(FVector(FrontX, Lower.Min.Y, Lower.Min.Z), FVector(FrontX + FirewallCm, Lower.Max.Y, Lower.Max.Z)));
	Result.Add(FBox(FVector(BackX, Lower.Min.Y, Lower.Min.Z), FVector(FrontX, Lower.Max.Y, Lower.Min.Z + FloorCm)));
	Result.Add(FBox(FVector(Lower.Min.X, -Narrow, Lower.Min.Z), FVector(BackX, Narrow, Lower.Max.Z)));
	for (int32 Seat = 0; Seat < Layout.Seats.Num(); ++Seat)
	{
		const FVector Hips = Seats.GetHipsCm(Seat);
		Result.Add(Cushion.ShiftBy(Hips));
		Result.Add(Backrest.ShiftBy(Hips));
	}
	for (int32 Index = 1; Index < Boxes.Num(); ++Index)
	{
		// Dachaufbau: Dach und vier Säulen
		const FBox& Upper = Boxes[Index];
		Result.Add(FBox(FVector(Upper.Min.X, Upper.Min.Y, Upper.Max.Z - RoofCm), Upper.Max));
		for (const double X : { Upper.Min.X, Upper.Max.X - PillarCm })
		{
			for (const double Y : { Upper.Min.Y, Upper.Max.Y - PillarCm })
			{
				Result.Add(FBox(FVector(X, Y, Upper.Min.Z), FVector(X + PillarCm, Y + PillarCm, Upper.Max.Z - RoofCm)));
			}
		}
	}
	return Result;
}

FTransform SLCabinShape::MakeDoor(const USLVehicleSeatComponent& Seats, int32 Door, double AngleDeg)
{
	const FSLDoorSpec& Spec = Seats.GetLayout().Doors[Door];
	const FVector Closed = Spec.HingeCm + FVector(-Spec.LengthCm / 2.0, -Spec.GetSide() * DoorCm / 2.0, Spec.HeightCm / 2.0);
	const FQuat Turn(FVector::UpVector, FMath::DegreesToRadians(-Spec.GetSide() * AngleDeg));
	return FTransform(Turn, Spec.Turn(Closed, AngleDeg), FVector(Spec.LengthCm, DoorCm, Spec.HeightCm) / UnitCubeCm);
}

FTransform SLCabinShape::MakeSteeringWheel(const USLVehicleSeatComponent& Seats, double WheelDeg)
{
	const FTransform Column = Seats.GetSteeringWheelCm();

	// Nach rechts gelenkt sinkt die rechte Hälfte des Balkens.
	const FQuat Turn(FVector::ForwardVector, FMath::DegreesToRadians(-WheelDeg));
	return FTransform(Column.GetRotation() * Turn, Column.GetLocation(), FVector(2.0, Seats.GetLayout().SteeringRadiusCm * 2.0, 4.0) / UnitCubeCm);
}
