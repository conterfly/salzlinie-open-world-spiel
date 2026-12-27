#include "SLEntryPoses.h"

#include "SLSeatLayout.h"
#include "SLVehicleSeatComponent.h"

namespace
{
	/** Maße der Figur, passend zur Gliederpuppe. Ein Skelett gleicht kleine Unterschiede mit seinen Armen und Beinen aus. */
	constexpr double ShoulderHeightCm = 55.0;
	constexpr double ShoulderSideCm = 23.0;
	constexpr double ArmCm = 58.0;
	constexpr double FootSideCm = 9.0;
	constexpr double StandHipCm = 91.0;
	constexpr double LegHalfCm = 42.5;
	constexpr double LegRadiusCm = 8.0;
	constexpr double HeelCm = 9.0;
	constexpr double ToeCm = 19.0;
	constexpr double BackRadiusCm = 13.0;
	constexpr double HeadHeightCm = 76.0;
	constexpr double HeadRadiusCm = 14.0;

	/** Rückenlehne */
	constexpr double ReclineDeg = 20.0;

	/** So weit duckt sich die Figur unter der Dachkante. */
	constexpr double DuckDeg = 35.0;

	/** Blick der Figur in der Türöffnung, zum Auto hin. */
	constexpr double OpeningYawDeg = 20.0;

	/** Höhe, um die ein Fuß über den Schweller steigt. */
	constexpr double SillCm = 20.0;

	/** Anteil der Türbewegung, ab dem die Figur in die Öffnung tritt. */
	constexpr double StepInFrom01 = 0.4;

	/** Mitte der Kapsel über der Hüfte am Ende des Sprungs. Dort hocken die Füße am unteren Ende der Kapsel. */
	constexpr double JumpLiftCm = 47.0;

	/** Zusammengerollt und kopfüber liegt der Oberkörper auf den Knien, damit die Figur über den Rücken rollt. */
	constexpr double TuckDeg = 75.0;

	double Smooth(double Value)
	{
		return FMath::SmoothStep(0.0, 1.0, Value);
	}

	/** Fortschritt innerhalb eines Zeitfensters. */
	double Window(double Time01, double From, double To)
	{
		return Smooth((Time01 - From) / (To - From));
	}

	/** Bogen von From nach To, der auf Via zuläuft. */
	FVector Curve(const FVector& From, const FVector& Via, const FVector& To, double Time01)
	{
		return FMath::Lerp(FMath::Lerp(From, Via, Time01), FMath::Lerp(Via, To, Time01), Time01);
	}

	FQuat MakeYaw(double YawDeg)
	{
		return FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDeg));
	}

	FVector GetSideStep(int32 Index, double Cm)
	{
		return FVector(0.0, Index == 0 ? -Cm : Cm, 0.0);
	}

	/** Füße und Hände beim Überschlag, von der Hüfte aus. Curl01 ist 1 zusammengerollt und 0 aufrecht. */
	FVector GetTumbleFootCm(double Curl01)
	{
		return FMath::Lerp(FVector(0.0, 0.0, -StandHipCm), FVector(25.0, 0.0, -45.0), Curl01);
	}

	FVector GetTumbleHandCm(double Curl01)
	{
		return FMath::Lerp(FVector(5.0, 0.0, -5.0), FVector(50.0, 0.0, 30.0), Curl01);
	}

	/** Geduckt auf den Füßen, gestreckt auf allen vieren und auf dem Rücken, eingerollt kopfüber. */
	double GetTumbleLeanDeg(double RollDeg, double Curl01)
	{
		const double Up = FMath::Cos(FMath::DegreesToRadians(RollDeg));
		return FMath::Square(Up) * (Up > 0.0 ? DuckDeg : TuckDeg) * Curl01;
	}

	/** So hoch liegt die Hüfte, wenn der tiefste Körperteil den Boden gerade berührt. */
	double GetTumbleHipCm(double RollDeg, double Curl01)
	{
		const FQuat Roll = FRotator(-RollDeg, 0.0, 0.0).Quaternion();
		const FQuat Chest = Roll * FRotator(-GetTumbleLeanDeg(RollDeg, Curl01), 0.0, 0.0).Quaternion();
		double HipCm = BackRadiusCm;
		const auto Support = [&HipCm](const FVector& Point, double RadiusCm)
		{
			HipCm = FMath::Max(HipCm, RadiusCm - Point.Z);
		};

		const FVector Foot = GetTumbleFootCm(Curl01);
		Support(Roll.RotateVector(Foot - FVector(HeelCm, 0.0, 0.0)), 0.0);
		Support(Roll.RotateVector(Foot + FVector(ToeCm, 0.0, 0.0)), 0.0);
		// Das Knie steht nach vorn heraus, so weit das gebeugte Bein es zulässt.
		const double BendCm = FMath::Sqrt(FMath::Max(0.0, FMath::Square(LegHalfCm) - Foot.SizeSquared() / 4.0));
		Support(Roll.RotateVector(Foot / 2.0 + FVector(-Foot.Z, 0.0, Foot.X).GetSafeNormal() * BendCm), LegRadiusCm);
		Support(Roll.RotateVector(GetTumbleHandCm(Curl01)), LegRadiusCm);
		Support(Chest.RotateVector(FVector(0.0, 0.0, ShoulderHeightCm)), BackRadiusCm);
		Support(Chest.RotateVector(FVector(0.0, 0.0, HeadHeightCm)), HeadRadiusCm);
		return HipCm;
	}
}

void FSLEntryPoses::Setup(const USLVehicleSeatComponent& NewSeats, int32 NewDoor, double NewDoorLimitDeg, const FVector& NewStandCenter)
{
	Seats = &NewSeats;
	Layout = &NewSeats.GetLayout();
	Door = NewDoor;
	DoorLimitDeg = NewDoorLimitDeg;
	const FSLDoorSpec& Spec = Layout->Doors[Door];
	Side = Spec.GetSide();
	Handle = Seats->GetHandleCm(Door);

	StandCenter = NewStandCenter;
	OpeningCenter = FVector(Spec.HingeCm.X - 72.0, Spec.HingeCm.Y + Side * 40.0, StandCenter.Z);

	// Die Schulter der Greifhand steht genau vor dem Griff.
	const FVector2D ToHandle(Handle - StandCenter);
	const double ShoulderDeg = FMath::RadiansToDegrees(FMath::Asin(FMath::Min(ShoulderSideCm / FMath::Max(ToHandle.Size(), ShoulderSideCm), 1.0)));
	StandYawDeg = FMath::RadiansToDegrees(FMath::Atan2(ToHandle.Y, ToHandle.X)) - Side * ShoulderDeg;
	StartCenter = StandCenter;
	StartYawDeg = StandYawDeg;
}

void FSLEntryPoses::StartFrom(const FVector& Center, double YawDeg)
{
	StartCenter = Center;
	StartYawDeg = StandYawDeg + FMath::FindDeltaAngleDegrees(StandYawDeg, YawDeg);
}

FSLEntryStep FSLEntryPoses::Open(double Sec, double TotalSec) const
{
	const double SwingSec = Layout->OpenSec - ReachSec;
	const double Reach01 = Smooth(Sec / ReachSec);
	const double Swing01 = FMath::Clamp((Sec - TotalSec + SwingSec) / SwingSec, 0.0, 1.0);
	const double StepIn01 = Window(Swing01, StepInFrom01, 1.0);

	FSLEntryStep Step;
	Step.DoorDeg = DoorLimitDeg * Smooth(Swing01);

	// Die Figur weicht der Tür nach hinten aus und tritt dann hinter ihr in die Öffnung.
	const FVector Back = StandCenter + FVector(-12.0, Side * 2.0, 0.0);
	const FVector Outside = FMath::Lerp(FMath::Lerp(StartCenter, StandCenter, Reach01), Back, Smooth(Step.DoorDeg / GripUntilDeg));
	Step.Center = FMath::Lerp(Outside, OpeningCenter, StepIn01);
	Step.YawDeg = FMath::Lerp(FMath::Lerp(StartYawDeg, StandYawDeg, Reach01), -Side * OpeningYawDeg, StepIn01);

	const int32 Hand = GetDoorHand();
	const double Release01 = Smooth((Step.DoorDeg - GripUntilDeg) / 15.0);
	Step.Pose.Hands[Hand] = Layout->Doors[Door].Turn(Handle, Step.DoorDeg);
	Step.Pose.Hands01[Hand] = Reach01 * (1.0 - Release01);
	return Step;
}

FVector FSLEntryPoses::GetLapCm(const FVector& Hips, int32 Hand)
{
	return Hips + FVector(30.0, 0.0, 14.0) + GetSideStep(Hand, 13.0);
}

FVector FSLEntryPoses::LimitReach(const FSLBodyPose& Pose, int32 Hand, const FVector& Target)
{
	const FQuat Chest = Pose.HipsRotation * FRotator(-Pose.LeanDeg, 0.0, 0.0).Quaternion();
	const FVector Shoulder = Pose.Hips + Chest.RotateVector(FVector(0.0, 0.0, ShoulderHeightCm) + GetSideStep(Hand, ShoulderSideCm));
	return Shoulder + (Target - Shoulder).GetClampedToMaxSize(ArmCm);
}

FSLEntryStep FSLEntryPoses::MakeSeated(const FVector& Hips, const FVector& Feet, bool bAtWheel, double WheelDeg) const
{
	FSLEntryStep Step;
	Step.Center = Hips;
	Step.Pose.Hips = Hips;
	Step.Pose.Hips01 = 1.0;
	Step.Pose.LeanDeg = -ReclineDeg;
	Step.Pose.Feet01 = 1.0;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		Step.Pose.Feet[Index] = Feet + GetSideStep(Index, FootSideCm);
		Step.Pose.Hands[Index] = bAtWheel ? Seats->GetSteeringHandCm(Index, WheelDeg) : GetLapCm(Hips, Index);
		Step.Pose.Hands01[Index] = 1.0;
	}
	return Step;
}

FSLEntryStep FSLEntryPoses::Sit(double Time01) const
{
	const int32 Seat = Layout->Doors[Door].SeatIndex;
	const FVector Hips = Seats->GetHipsCm(Seat);
	const FVector Feet = Seats->GetFeetCm(Seat);
	const double Moved01 = Smooth(Time01);
	const double Pose01 = Window(Time01, 0.0, 0.25);

	FSLEntryStep Step;
	Step.Center = Curve(OpeningCenter, Hips + FVector(0.0, Side * 38.0, 2.0), Hips, Moved01);
	Step.YawDeg = -Side * OpeningYawDeg * (1.0 - Moved01);
	Step.DoorDeg = DoorLimitDeg;
	Step.Correct01 = Window(Time01, 0.75, 1.0);
	Step.Pose.Hips = Step.Center;
	Step.Pose.HipsRotation = MakeYaw(Step.YawDeg);
	Step.Pose.Hips01 = Pose01;
	Step.Pose.LeanDeg = DuckDeg * FMath::Sin(UE_DOUBLE_PI * Moved01) - ReclineDeg * Moved01;
	Step.Pose.Feet01 = Pose01;

	// Zuerst steigt der Fuß auf der Seite des Autos ein, dann folgt der andere.
	const FQuat OpeningTurn = MakeYaw(-Side * OpeningYawDeg);
	const FVector Ground = OpeningCenter - FVector(0.0, 0.0, StandHipCm);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const bool bFirst = Index != GetDoorHand();
		const FVector From = Ground + OpeningTurn.RotateVector(GetSideStep(Index, FootSideCm));
		const FVector To = Feet + GetSideStep(Index, FootSideCm);
		const FVector Via((From.X + To.X) / 2.0, Layout->Doors[Door].HingeCm.Y, Layout->Doors[Door].HingeCm.Z + SillCm * 2.0);
		Step.Pose.Feet[Index] = Curve(From, Via, To, bFirst ? Window(Time01, 0.1, 0.65) : Window(Time01, 0.4, 1.0));
		Step.Pose.Hands[Index] = GetLapCm(Step.Pose.Hips, Index);
		Step.Pose.Hands01[Index] = Pose01;
	}
	return Step;
}

FSLEntryStep FSLEntryPoses::Close(double Time01) const
{
	const int32 Seat = Layout->Doors[Door].SeatIndex;
	const bool bAtWheel = Seat == USLSeatLayout::DriverSeat;
	FSLEntryStep Step = MakeSeated(Seats->GetHipsCm(Seat), Seats->GetFeetCm(Seat), bAtWheel, 0.0);
	Step.DoorDeg = DoorLimitDeg * (1.0 - FMath::Square(Time01));

	const FVector InnerGrip = Layout->Doors[Door].Turn(Handle - FVector(0.0, Side * 8.0, 0.0), Step.DoorDeg);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector Home = Step.Pose.Hands[Index];
		const FVector Lap = GetLapCm(Step.Pose.Hips, Index);
		Step.Pose.Hands[Index] = FMath::Lerp(Lap, Home, Smooth(Time01));
		if (Index == GetDoorHand())
		{
			// Die Hand streckt sich zur Tür und zieht sie zu, sobald sie in Reichweite kommt.
			const FVector AtDoor = LimitReach(Step.Pose, Index, InnerGrip);
			Step.Pose.Hands[Index] = FMath::Lerp(FMath::Lerp(Lap, AtDoor, Window(Time01, 0.0, 0.3)), Home, Window(Time01, 0.7, 1.0));
		}
	}
	return Step;
}

FSLEntryStep FSLEntryPoses::Slide(double Time01) const
{
	const int32 FromSeat = Layout->Doors[Door].SeatIndex;
	const double Moved01 = Smooth(Time01);
	const double Lift = FMath::Sin(UE_DOUBLE_PI * Moved01);
	const FVector Hips = FMath::Lerp(Seats->GetHipsCm(FromSeat), Seats->GetHipsCm(USLSeatLayout::DriverSeat), Moved01) + FVector(0.0, 0.0, 10.0 * Lift);
	const FVector Feet = FMath::Lerp(Seats->GetFeetCm(FromSeat), Seats->GetFeetCm(USLSeatLayout::DriverSeat), Moved01) + FVector(0.0, 0.0, 12.0 * Lift);
	FSLEntryStep Step = MakeSeated(Hips, Feet, /*bAtWheel*/ true, 0.0);
	Step.Pose.LeanDeg += DuckDeg * Lift;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector Wheel = LimitReach(Step.Pose, Index, Step.Pose.Hands[Index]);
		Step.Pose.Hands[Index] = FMath::Lerp(GetLapCm(Hips, Index), Wheel, Moved01);
	}
	return Step;
}

FSLEntryStep FSLEntryPoses::Drive(double WheelDeg) const
{
	return MakeSeated(Seats->GetHipsCm(USLSeatLayout::DriverSeat), Seats->GetFeetCm(USLSeatLayout::DriverSeat), /*bAtWheel*/ true, WheelDeg);
}

FSLEntryStep FSLEntryPoses::Climb(double Time01, const FVector& Target, const FQuat& Upright, double Out) const
{
	/** Bis hierhin durchs Fenster, danach auf die Füße. */
	constexpr double WindowAt01 = 0.4;
	const FSLEntryStep Seated = Drive(0.0);
	const FVector Up = Upright.GetUpVector();
	const FVector WindowCm(Handle.X + 12.0, Out * FMath::Abs(Handle.Y), Handle.Z + 30.0);

	// Im Fenster liegt die Figur bäuchlings, Kopf voraus.
	const FQuat Prone = FRotationMatrix::MakeFromZX(FVector(0.0, Out, 0.0) + Up * 0.3, -Up).ToQuat();
	const double In01 = Window(Time01, 0.0, WindowAt01);
	const double Out01 = Window(Time01, WindowAt01, 1.0);
	const double Loose01 = 1.0 - Window(Time01, 0.8, 1.0);

	FSLEntryStep Step;
	Step.Pose.Hips = In01 < 1.0 ? FMath::Lerp(Seated.Pose.Hips, WindowCm, In01) : Curve(WindowCm, FMath::Lerp(WindowCm, Target, 0.5) + Up * 30.0, Target, Out01);
	Step.Pose.HipsRotation = In01 < 1.0 ? FQuat::Slerp(FQuat::Identity, Prone, In01) : FQuat::Slerp(Prone, Upright, Out01);
	Step.Pose.LeanDeg = FMath::Lerp(-ReclineDeg, 0.0, In01);
	Step.Center = Step.Pose.Hips;
	Step.Pose.Hips01 = Loose01;
	Step.Pose.Feet01 = Loose01;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector Foot = Step.Pose.Hips + Step.Pose.HipsRotation.RotateVector(FVector(0.0, 0.0, -StandHipCm) + GetSideStep(Index, FootSideCm));
		const FVector Hand = Step.Pose.Hips + Step.Pose.HipsRotation.RotateVector(FVector(25.0, 0.0, 85.0) + GetSideStep(Index, ShoulderSideCm));
		Step.Pose.Feet[Index] = FMath::Lerp(Seated.Pose.Feet[Index], Foot, In01);
		Step.Pose.Hands[Index] = FMath::Lerp(Seated.Pose.Hands[Index], Hand, In01);
		Step.Pose.Hands01[Index] = 1.0 - Window(Time01, 0.6, 0.9);
	}
	return Step;
}

FSLEntryStep FSLEntryPoses::Jump(double Time01) const
{
	const double Moved01 = Smooth(Time01);
	const FVector Hips = Seats->GetHipsCm(Layout->Doors[Door].SeatIndex);
	const FVector Outside(Hips.X - 20.0, Layout->Doors[Door].HingeCm.Y + Side * 65.0, Hips.Z + 20.0);

	FSLEntryStep Step = Drive(0.0);
	const FSLBodyPose Seated = Step.Pose;
	Step.DoorDeg = DoorLimitDeg * Smooth(Time01 * 2.0);
	Step.Pose = MakeTumble(Curve(Hips, Hips + FVector(0.0, Side * 40.0, 25.0), Outside, Moved01), FQuat::Identity, 0.0, 1.0, 1.0);
	Step.Pose.LeanDeg = FMath::Lerp(Seated.LeanDeg, Step.Pose.LeanDeg, Moved01);
	Step.Center = Step.Pose.Hips + FVector(0.0, 0.0, JumpLiftCm * Moved01);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		Step.Pose.Feet[Index] = FMath::Lerp(Seated.Feet[Index], Step.Pose.Feet[Index], Moved01);
		Step.Pose.Hands[Index] = FMath::Lerp(Seated.Hands[Index], Step.Pose.Hands[Index], Moved01);
	}
	return Step;
}

FSLBodyPose FSLEntryPoses::Tumble(const FVector& Ground, const FQuat& Heading, double RollDeg, double Curl01, double Weight01)
{
	return MakeTumble(Ground + FVector(0.0, 0.0, GetTumbleHipCm(RollDeg, Curl01)), Heading, RollDeg, Curl01, Weight01);
}

FSLBodyPose FSLEntryPoses::MakeTumble(const FVector& Hips, const FQuat& Heading, double RollDeg, double Curl01, double Weight01)
{
	const FVector FootCm = GetTumbleFootCm(Curl01);
	const FVector HandCm = GetTumbleHandCm(Curl01);
	FSLBodyPose Pose;
	Pose.Hips = Hips;
	Pose.HipsRotation = Heading * FRotator(-RollDeg, 0.0, 0.0).Quaternion();
	Pose.Hips01 = Weight01;
	Pose.LeanDeg = GetTumbleLeanDeg(RollDeg, Curl01);
	Pose.Feet01 = Weight01;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		Pose.Feet[Index] = Hips + Pose.HipsRotation.RotateVector(FootCm + GetSideStep(Index, FootSideCm));
		Pose.Hands[Index] = Hips + Pose.HipsRotation.RotateVector(HandCm + GetSideStep(Index, ShoulderSideCm));
		Pose.Hands01[Index] = Weight01;
	}
	return Pose;
}
