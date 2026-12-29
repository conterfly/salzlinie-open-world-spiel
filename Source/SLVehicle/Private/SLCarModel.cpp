#include "SLCarModel.h"
#include "SLSeatLayout.h"
#include "SLVehiclePhys.h"
#include "SLVehicleUnits.h"

namespace
{
	/** Füße des Fahrers vor der Hüfte, dazu ihre Höhe über der Unterkante der Tür. */
	constexpr double FeetAheadCm = 75.0;
	constexpr double FeetAboveSillCm = 2.0;
	/** Hinten ist weniger Platz für die Beine. */
	constexpr double RearFeetAheadCm = 52.0;
	/** Lenkrad vor und über der Hüfte. */
	constexpr double WheelAheadCm = 36.0;
	constexpr double WheelAboveCm = 36.0;
	/** Türgriff kurz vor der Hinterkante, knapp unter der Oberkante des Blechs. */
	constexpr double HandleFromEdgeCm = 13.0;
	constexpr double HandleFromTopCm = 4.0;
	constexpr double HandleOutCm = 2.0;
	/** Zum Öffnen steht man neben dem Griff, ein Stück hinter ihm. */
	constexpr double StandBehindCm = 26.0;
	constexpr double StandOutCm = 36.0;
	/** Spalt zwischen Vordertür und Hintertür. */
	constexpr double CarDoorGapCm = 2.0;

	FSLDoorSpec MakeDoor(const FVector& HingeCm, double LengthCm, double HeightCm, int32 Seat, const TCHAR* Socket)
	{
		const double Side = HingeCm.Y < 0.0 ? -1.0 : 1.0;
		FSLDoorSpec Door;
		Door.HandleSocket = Socket;
		Door.HingeCm = HingeCm;
		Door.LengthCm = static_cast<float>(LengthCm);
		Door.HeightCm = static_cast<float>(HeightCm);
		Door.HandleCm = HingeCm + FVector(HandleFromEdgeCm - LengthCm, Side * HandleOutCm, HeightCm - HandleFromTopCm);
		Door.StandCm = FVector(Door.HandleCm.X - StandBehindCm, HingeCm.Y + Side * StandOutCm, 0.0);
		Door.SeatIndex = Seat;
		return Door;
	}
}

USLSeatLayout* USLCarModel::MakeSeatLayout(UObject& Outer) const
{
	USLSeatLayout* const Layout = NewObject<USLSeatLayout>(&Outer, NAME_None, RF_Transient);
	const USLVehiclePhys* const Numbers = Phys != nullptr ? Phys.Get() : GetDefault<USLVehiclePhys>();
	const double HalfWidthCm = Numbers->WidthM * SLVehicleUnits::CmPerM / 2.0;

	Layout->Doors.Reset();
	Layout->Seats.Reset();
	const int32 RowCount = RearSeatCm > 0.0f ? 2 : 1;
	const TCHAR* const HandleSockets[] = { TEXT("Handle_FL"), TEXT("Handle_FR"), TEXT("Handle_RL"), TEXT("Handle_RR") };
	const TCHAR* const SeatSockets[] = { TEXT("Seat_Driver"), TEXT("Seat_Passenger"), TEXT("Seat_RL"), TEXT("Seat_RR") };
	for (int32 Row = 0; Row < RowCount; ++Row)
	{
		const double HingeX = Row == 0 ? DoorHingeXCm : DoorHingeXCm - DoorLengthCm - CarDoorGapCm;
		const double LengthCm = Row == 0 ? DoorLengthCm : RearDoorLengthCm;
		for (const double Side : { -1.0, 1.0 })
		{
			const int32 Seat = Layout->Seats.Num();
			FSLSeatSpec& Spec = Layout->Seats.AddDefaulted_GetRef();
			Spec.SeatSocket = SeatSockets[Seat];
			Spec.HipsCm = FVector(SeatXCm - Row * RearSeatCm, Side * SeatYCm, SeatZCm);
			Spec.FeetCm = FVector(Spec.HipsCm.X + (Row == 0 ? FeetAheadCm : RearFeetAheadCm), Side * SeatYCm, SillZCm + FeetAboveSillCm);
			Layout->Doors.Add(MakeDoor(FVector(HingeX, Side * HalfWidthCm, SillZCm), LengthCm, DoorHeightCm, Seat, HandleSockets[Seat]));
		}
	}
	Layout->MaxDoorDeg = MaxDoorDeg;
	Layout->SteeringCm = FVector(SeatXCm + WheelAheadCm, -SeatYCm, SeatZCm + WheelAboveCm);
	Layout->SteeringTiltDeg = SteeringTiltDeg;
	return Layout;
}
