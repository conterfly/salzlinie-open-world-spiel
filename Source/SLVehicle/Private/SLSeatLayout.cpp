#include "SLSeatLayout.h"

#include "Animation/AnimMontage.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

namespace
{
	/** Sitze, die weiter auseinander stehen, gehören zu verschiedenen Reihen. */
	constexpr double SameRowCm = 40.0;
}

FVector FSLDoorSpec::Turn(const FVector& ClosedCm, double DoorDeg) const
{
	// Beide Vordertüren schwingen mit der Hinterkante nach außen.
	return HingeCm + FQuat(FVector::UpVector, FMath::DegreesToRadians(-GetSide() * DoorDeg)).RotateVector(ClosedCm - HingeCm);
}

USLSeatLayout::USLSeatLayout()
{
	// Maße der Referenz-Limousine: 1,84 m breit, Sitze 76 cm auseinander
	FSLDoorSpec Left;
	Left.HandleSocket = TEXT("Handle_FL");
	Left.HingeCm = FVector(75.0, -92.0, 25.0);
	Left.HandleCm = FVector(-22.0, -94.0, 86.0);
	Left.StandCm = FVector(-48.0, -128.0, 0.0);
	Left.SeatIndex = DriverSeat;

	const FVector Mirror(1.0, -1.0, 1.0);
	FSLDoorSpec Right = Left;
	Right.HandleSocket = TEXT("Handle_FR");
	Right.HingeCm *= Mirror;
	Right.HandleCm *= Mirror;
	Right.StandCm *= Mirror;
	Right.SeatIndex = 1;
	Doors = { Left, Right };

	FSLSeatSpec Driver;
	Driver.SeatSocket = TEXT("Seat_Driver");
	Driver.HipsCm = FVector(-5.0, -38.0, 50.0);
	Driver.FeetCm = FVector(70.0, -38.0, 27.0);

	FSLSeatSpec Passenger = Driver;
	Passenger.SeatSocket = TEXT("Seat_Passenger");
	Passenger.HipsCm *= Mirror;
	Passenger.FeetCm *= Mirror;
	Seats = { Driver, Passenger };
}

TArray<int32> USLSeatLayout::GetDoorsFor(int32 Seat) const
{
	TArray<int32> Result;
	for (const bool bOwn : { true, false })
	{
		for (int32 Index = 0; Index < Doors.Num(); ++Index)
		{
			const int32 Other = Doors[Index].SeatIndex;
			// Hinüberrutschen geht nur in derselben Reihe.
			if ((Other == Seat) == bOwn && Seats.IsValidIndex(Other) && Seats.IsValidIndex(Seat)
				&& FMath::Abs(Seats[Other].HipsCm.X - Seats[Seat].HipsCm.X) < SameRowCm)
			{
				Result.Add(Index);
			}
		}
	}
	return Result;
}

#if WITH_EDITOR
EDataValidationResult USLSeatLayout::IsDataValid(FDataValidationContext& Context) const
{
	// Grenzen und Pflichtfelder prüft USLDefinitionValidator.
	EDataValidationResult Result = CombineDataValidationResults(Super::IsDataValid(Context), EDataValidationResult::Valid);
	const auto AddProblem = [&Context, &Result](const FString& Problem)
	{
		Context.AddError(FText::FromString(Problem));
		Result = EDataValidationResult::Invalid;
	};

	bool bDriverHasDoor = false;
	for (int32 Index = 0; Index < Doors.Num(); ++Index)
	{
		const FSLDoorSpec& Door = Doors[Index];
		bDriverHasDoor |= Door.SeatIndex == DriverSeat;
		if (!Seats.IsValidIndex(Door.SeatIndex))
		{
			AddProblem(FString::Printf(TEXT("Doors[%d]: SeatIndex %d gibt es nicht"), Index, Door.SeatIndex));
		}
		if (FMath::Abs(Door.StandCm.Y) <= FMath::Abs(Door.HingeCm.Y) || Door.StandCm.Y * Door.HingeCm.Y <= 0.0)
		{
			AddProblem(FString::Printf(TEXT("Doors[%d]: StandCm muss neben dem Auto liegen, auf der Seite der Tuer"), Index));
		}
		if (FVector::Dist2D(Door.HandleCm, Door.HingeCm) > Door.LengthCm + 10.0)
		{
			AddProblem(FString::Printf(TEXT("Doors[%d]: HandleCm liegt nicht auf der Tuer"), Index));
		}
	}
	if (!bDriverHasDoor)
	{
		AddProblem(TEXT("Keine Tuer fuehrt zum Sitz 0, dem Fahrersitz"));
	}
	return Result;
}
#endif
