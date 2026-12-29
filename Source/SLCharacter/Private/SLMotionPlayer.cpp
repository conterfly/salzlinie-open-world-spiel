#include "SLMotionPlayer.h"

#include "SLLocomotionStyleDef.h"
#include "SLMotionDatabase.h"
#include "SLMotionSchema.h"

namespace
{
	/** Unter diesem Ziel hält die Figur an. */
	constexpr double StandCmPerSec = 25.0;

	/** Darunter steht sie schon. */
	constexpr double StillCmPerSec = 10.0;

	/** Ab diesem Ziel joggt oder sprintet sie. Die Datenbanken überlappen sich dort. */
	constexpr double JogFromCmPerSec = 230.0;
	constexpr double SprintFromCmPerSec = 440.0;

	/** So weit dreht sie sich in der nächsten Sekunde, bevor es als Drehung zählt. */
	constexpr double TurnDeg = 50.0;

	/** Ändert sich das Ziel so stark, wartet die Suche nicht auf ihren Takt. */
	constexpr double NewGoalCmPerSec = 100.0;
	constexpr double MinSearchGapSec = 0.04;

	/** Zeitkonstante für Tempo und Schrittlänge */
	constexpr double SpeedBlendSec = 0.1;

	/** In der Luft laufen die Beine fast nicht weiter und ziehen sich etwas an. */
	constexpr double AirRateFactor = 0.25;
	constexpr double AirLiftCm = 9.0;
	constexpr double AirBlendSec = 0.08;

	/** Ein ganz gestrecktes Bein zittert, siehe FSLLegMath. */
	constexpr double MaxLegCm = (FSLMotionSkeleton::ThighCm + FSLMotionSkeleton::CalfCm) * 0.998;

	/** So weit hebt sich die Ferse höchstens zusätzlich. */
	constexpr double MaxHeelRollDeg = 40.0;

	/** Senken geht schnell, sonst reicht das Bein nicht. Das Aufrichten darf dauern. */
	constexpr double DropSec = 0.04;
	constexpr double RiseSec = 0.25;
	constexpr double MaxDropCm = 8.0;

	/** Fehlt dem Bein mehr, löst sich der Fuß vom Boden. */
	constexpr double MaxMissingCm = 5.0;

	/** So schnell senkt sich der Ballen beim Aufsetzen, wenn der Übergang ihn noch hochhält. Ab der Höhe darunter steht er. */
	constexpr double SettleCmPerSec = 300.0;
	constexpr double PlantLiftCm = 0.5;

	/** Dreht sich die Figur über einem stehenden Fuß so weit, setzt er um. */
	constexpr double MaxFootTurnDeg = 40.0;

	FQuat MakeYaw(double YawDeg)
	{
		return FQuat(FVector::UpVector, FMath::DegreesToRadians(YawDeg));
	}

	/** Kürzeste Drehung als Achse mal Winkel. */
	FVector ToRotationVector(const FQuat& Rotation)
	{
		const double Sign = Rotation.W < 0.0 ? -1.0 : 1.0;
		const FVector Axis(Rotation.X * Sign, Rotation.Y * Sign, Rotation.Z * Sign);
		const double Sin = Axis.Size();
		return Sin < UE_SMALL_NUMBER ? Axis * 2.0 : Axis * (2.0 * FMath::Atan2(Sin, Rotation.W * Sign) / Sin);
	}

	double GetFootYawDeg(const FQuat& Rotation)
	{
		const FVector Forward = Rotation.GetForwardVector();
		return FMath::RadiansToDegrees(FMath::Atan2(Forward.Y, Forward.X));
	}
}

FSLFootContact FSLMotionResult::GetContact(int32 Side, const FSLMotionInput& Input) const
{
	/** Die Mitte der Sohle liegt so weit hinter dem Ballen. */
	constexpr double BehindBallCm = 9.0;
	const FFoot& Foot = Feet[Side];
	FSLFootContact Contact;
	Contact.YawDeg = Input.YawDeg + GetFootYawDeg(Foot.Rotation);
	Contact.Location = Foot.SoleCm - MakeYaw(Contact.YawDeg).GetForwardVector() * (BehindBallCm * Input.LegFactor);
	Contact.bPlanted = Foot.bPlanted;
	return Contact;
}

void FSLMotionPlayer::FOffset::Decay(double DeltaTime, double HalfSec)
{
	// Kritisch gedämpfte Feder: geht ohne Überschwingen auf 0 und beginnt mit dem Tempo, das die alte Aufnahme hatte.
	const double Damping = 2.0 * FMath::Loge(2.0) / HalfSec;
	const FVector Slope = Velocity + Value * Damping;
	const double Rest = FMath::Exp(-Damping * DeltaTime);
	Value = (Value + Slope * DeltaTime) * Rest;
	Velocity = (Velocity - Slope * (Damping * DeltaTime)) * Rest;
}

const FSLMotionResult& FSLMotionPlayer::Advance(const FSLMotionInput& Input)
{
	if (!ensureMsgf(Input.Motion != nullptr && Input.Motion->IsReady(), TEXT("FSLMotionPlayer braucht fertige Aufnahmen")) || Input.DeltaTime <= 0.0)
	{
		return Result;
	}
	if (!bStarted)
	{
		Start(Input);
	}
	Air01 += ((Input.bInAir ? 1.0 : 0.0) - Air01) * (1.0 - FMath::Exp(-Input.DeltaTime / AirBlendSec));
	UpdateSpeed(Input);
	const FSLMotionClip& Clip = Input.Motion->Clips->Clips[Place.Clip];
	Place.Frame += Input.DeltaTime * USLMotionClips::Fps * RateFactor * FMath::Lerp(1.0, AirRateFactor, Air01);
	SinceSearchSec += Input.DeltaTime;

	const USLLocomotionStyleDef* const Style = Input.Style != nullptr ? Input.Style : Input.Motion->Styles[0].Get();
	const bool bAtEnd = Place.Frame >= Clip.FrameNum - 2;
	const bool bNewGoal = SearchedStyle != Style->ClipStyle || FVector2D::Distance(SearchedGoalCmPerSec, Input.Trajectory.GoalCmPerSec) > NewGoalCmPerSec;
	if (bAtEnd || SinceSearchSec >= Input.Motion->Schema->SearchSec || (bNewGoal && SinceSearchSec >= MinSearchGapSec))
	{
		Search(Input);
	}
	UpdatePose(Input);
	UpdateFeet(Input);
	return Result;
}

void FSLMotionPlayer::Start(const FSLMotionInput& Input)
{
	*this = FSLMotionPlayer();
	bStarted = true;
	Search(Input);
	if (!Place.IsValid())
	{
		Place = { 0, 0.0, false };
	}
	// Ohne Vorgeschichte gibt es nichts auszugleichen.
	for (FOffset& Joint : Joints)
	{
		Joint = FOffset();
	}
	Pelvis = FOffset();
	JumpCount = 0;
}

ESLMotionState FSLMotionPlayer::FindState(const FSLMotionInput& Input) const
{
	const double TurnedDeg = FMath::Abs(Input.Trajectory.Get(FSLTrajectory::RangeSec).YawDeg - Input.Trajectory.Get(0.0).YawDeg);
	const double GoalCmPerSec = Input.Trajectory.GoalCmPerSec.Size();
	if (TurnedDeg > TurnDeg)
	{
		return GoalCmPerSec < JogFromCmPerSec ? ESLMotionState::Turn : ESLMotionState::RunTurn;
	}
	if (GoalCmPerSec < StandCmPerSec)
	{
		return FVector2D(Input.VelocityCmPerSec).Size() < StillCmPerSec ? ESLMotionState::Stand : ESLMotionState::Stop;
	}
	return GoalCmPerSec < JogFromCmPerSec ? ESLMotionState::Walk : GoalCmPerSec < SprintFromCmPerSec ? ESLMotionState::Jog : ESLMotionState::Sprint;
}

FSLMotionFeatures FSLMotionPlayer::MakeQuery(const FSLMotionInput& Input) const
{
	// Füße: so, wie die laufende Aufnahme sie gerade bewegt. Der Rest folgt der Figur.
	FSLMotionFeatures Query;
	if (Place.IsValid())
	{
		Query = USLMotionSchema::Extract(*Input.Motion->Clips, Place);
	}
	const FSLTrajectory::FSample Now = Input.Trajectory.Get(0.0);
	const double Yaw = FMath::DegreesToRadians(Now.YawDeg);
	const double Cos = FMath::Cos(Yaw);
	const double Sin = FMath::Sin(Yaw);
	const auto Write = [&Query, Cos, Sin](int32 First, const FVector2D& Vector)
	{
		Query.Values[First] = static_cast<float>(Vector.X * Cos + Vector.Y * Sin);
		Query.Values[First + 1] = static_cast<float>(Vector.Y * Cos - Vector.X * Sin);
	};
	const double ToStandard = 1.0 / Input.LegFactor;
	for (int32 Index = 0; Index < FSLMotionFeatures::FutureCount; ++Index)
	{
		const FSLTrajectory::FSample Sample = Input.Trajectory.Get(FSLMotionFeatures::StepSec * (Index + 1));
		Write(FSLMotionFeatures::FutureStart + 2 * Index, (Sample.LocationCm - Now.LocationCm) * ToStandard);
		const double Turn = FMath::DegreesToRadians(Sample.YawDeg - Now.YawDeg);
		Query.Values[FSLMotionFeatures::DirectionStart + 2 * Index] = static_cast<float>(FMath::Cos(Turn));
		Query.Values[FSLMotionFeatures::DirectionStart + 2 * Index + 1] = static_cast<float>(FMath::Sin(Turn));
	}
	Write(FSLMotionFeatures::PastStart, (Input.Trajectory.Get(-FSLMotionFeatures::StepSec).LocationCm - Now.LocationCm) * ToStandard);
	Write(FSLMotionFeatures::VelocityStart, FVector2D(Input.VelocityCmPerSec) * ToStandard);
	Input.Motion->Schema->Normalize(Query);
	return Query;
}

bool FSLMotionPlayer::IsAllowed(const USLMotionChooser::FResult& Choice, const USLMotionClips& Clips) const
{
	const FSLMotionClip& Clip = Clips.Clips[Place.Clip];
	if (Clip.Style != Choice.ClipStyle || Place.Frame >= Clip.FrameNum - 2)
	{
		return false;
	}
	const uint8 Labels = Clips.GetFrame(Clip, FMath::RoundToInt32(Place.Frame)).Labels;
	return Choice.Databases.ContainsByPredicate([Labels](const USLMotionDatabase* Database)
	{
		return (Labels & (1 << static_cast<int32>(Database->Label))) != 0;
	});
}

void FSLMotionPlayer::Search(const FSLMotionInput& Input)
{
	const USLMotionChooser& Motion = *Input.Motion;
	const USLLocomotionStyleDef* const Style = Input.Style != nullptr ? Input.Style : Motion.Styles[0].Get();
	State = FindState(Input);
	SinceSearchSec = 0.0;
	SearchedGoalCmPerSec = Input.Trajectory.GoalCmPerSec;
	SearchedStyle = Style->ClipStyle;
	++SearchCount;
	const USLMotionChooser::FResult Choice = Motion.Choose(State, Style->ClipStyle, Input.Surface);
	const FSLMotionFeatures Query = MakeQuery(Input);
	FSLMotionHit Best;
	if (Place.IsValid() && IsAllowed(Choice, *Motion.Clips))
	{
		if (State == ESLMotionState::Stand)
		{
			// Atmen und Gewicht verlagern brauchen Zeit. Eine Suche fände nur immer wieder dasselbe ruhigste Bild.
			return;
		}
		// Weiterspielen kostet nichts, ein Wechsel muss sich lohnen.
		FSLMotionFeatures Continue = USLMotionSchema::Extract(*Motion.Clips, Place);
		Motion.Schema->Normalize(Continue);
		Best.Cost = USLMotionDatabase::GetCost(Query, Continue) * Motion.Schema->ContinueFactor;
	}
	for (const USLMotionDatabase* const Database : Choice.Databases)
	{
		Database->Search(Choice.ClipStyle, Query, Place, Best);
	}
	const FSLMotionPlace NewPlace = Best.Place.IsValid() ? Best.Place : Place;
	if (!NewPlace.IsValid())
	{
		return;
	}
	const bool bKeepArms = !Style->ArmsClip.IsNone() && Motion.Clips->Clips[NewPlace.Clip].Style != Style->ClipStyle;
	const int32 NewArmsClip = bKeepArms ? Motion.Clips->Clips.IndexOfByPredicate([Style](const FSLMotionClip& Clip) { return Clip.Name == Style->ArmsClip; }) : INDEX_NONE;
	if (Best.Place.IsValid() || NewArmsClip != ArmsClip)
	{
		JumpTo(*Motion.Clips, NewPlace, NewArmsClip);
	}
}

void FSLMotionPlayer::GetPose(const USLMotionClips& Clips, const FSLMotionPlace& Where, int32 Arms, FSLMotionPose& OutPose)
{
	Clips.GetPose(Where, OutPose);
	if (Arms != INDEX_NONE)
	{
		FSLMotionPose ArmsPose;
		Clips.GetPose({ Arms, 0.0, false }, ArmsPose);
		for (int32 Joint = static_cast<int32>(ESLMotionJoint::ClavicleL); Joint <= static_cast<int32>(ESLMotionJoint::HandR); ++Joint)
		{
			OutPose.Local[Joint] = ArmsPose.Local[Joint];
		}
	}
}

void FSLMotionPlayer::JumpTo(const USLMotionClips& Clips, const FSLMotionPlace& NewPlace, int32 NewArmsClip)
{
	// Tempo beider Aufnahmen aus zwei Haltungen kurz nacheinander
	constexpr double StepFrames = 0.5;
	constexpr double PerSec = USLMotionClips::Fps / StepFrames;
	const auto GetPair = [&Clips](FSLMotionPlace Where, int32 Arms, FSLMotionPose& OutNow, FSLMotionPose& OutNext)
	{
		GetPose(Clips, Where, Arms, OutNow);
		Where.Frame += StepFrames;
		GetPose(Clips, Where, Arms, OutNext);
	};
	FSLMotionPose NewNow;
	FSLMotionPose NewNext;
	GetPair(NewPlace, NewArmsClip, NewNow, NewNext);
	if (Place.IsValid())
	{
		FSLMotionPose OldNow;
		FSLMotionPose OldNext;
		GetPair(Place, ArmsClip, OldNow, OldNext);
		for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
		{
			FOffset& Offset = Joints[Joint];
			const FQuat Shown = FQuat::MakeFromRotationVector(Offset.Value) * OldNow.Local[Joint];
			const FVector OldSpeed = ToRotationVector(OldNext.Local[Joint] * OldNow.Local[Joint].Inverse()) * PerSec;
			const FVector NewSpeed = ToRotationVector(NewNext.Local[Joint] * NewNow.Local[Joint].Inverse()) * PerSec;
			Offset.Value = ToRotationVector(Shown * NewNow.Local[Joint].Inverse());
			Offset.Velocity += OldSpeed - NewSpeed;
		}
		Pelvis.Value += OldNow.PelvisCm - NewNow.PelvisCm;
		Pelvis.Velocity += ((OldNext.PelvisCm - OldNow.PelvisCm) - (NewNext.PelvisCm - NewNow.PelvisCm)) * PerSec;
	}
	Place = NewPlace;
	ArmsClip = NewArmsClip;
	++JumpCount;
}

void FSLMotionPlayer::UpdateSpeed(const FSLMotionInput& Input)
{
	const USLMotionSchema& Schema = *Input.Motion->Schema;
	const double WantedCmPerSec = FVector2D(Input.VelocityCmPerSec).Size() / Input.LegFactor;
	const double ClipCmPerSec = Input.Motion->Clips->GetVelocityCmPerSec(Place).Size();
	double Rate = 1.0;
	double Stride = 1.0;
	if (WantedCmPerSec > StandCmPerSec && ClipCmPerSec > StandCmPerSec && !Input.bInAir)
	{
		// Tempo und Schrittlänge teilen sich den Unterschied, wie beim Menschen.
		const double Ratio = WantedCmPerSec / ClipCmPerSec;
		Rate = FMath::Clamp<double>(FMath::Sqrt(Ratio), Schema.MinRateFactor, Schema.MaxRateFactor);
		Stride = FMath::Clamp<double>(Ratio / Rate, Schema.MinStrideFactor, Schema.MaxStrideFactor);
	}
	const double Follow01 = 1.0 - FMath::Exp(-Input.DeltaTime / SpeedBlendSec);
	RateFactor += (Rate - RateFactor) * Follow01;
	StrideFactor += (Stride - StrideFactor) * Follow01;
}

void FSLMotionPlayer::UpdatePose(const FSLMotionInput& Input)
{
	const double HalfSec = Input.Motion->Schema->BlendHalfSec;
	FSLMotionPose Source;
	GetPose(*Input.Motion->Clips, Place, ArmsClip, Source);
	Pelvis.Decay(Input.DeltaTime, HalfSec);
	Result.Pose.PelvisCm = Source.PelvisCm + Pelvis.Value;
	for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		Joints[Joint].Decay(Input.DeltaTime, HalfSec);
		Result.Pose.Local[Joint] = FQuat::MakeFromRotationVector(Joints[Joint].Value) * Source.Local[Joint];
	}
	Result.Body = FSLMotionSkeleton::ToGlobals(Result.Pose);
	for (FVector& Location : Result.Body.Location)
	{
		Location *= Input.LegFactor;
	}
}

void FSLMotionPlayer::UpdateFeet(const FSLMotionInput& Input)
{
	const USLMotionSchema& Schema = *Input.Motion->Schema;
	const FQuat Yaw = MakeYaw(Input.YawDeg);
	const FVector2D ClipVelocity = Input.Motion->Clips->GetVelocityCmPerSec(Place);
	const FVector2D Way = ClipVelocity.GetSafeNormal();
	const uint8 Contacts = Input.bInAir ? 0 : Input.Motion->Clips->GetContacts(Place);
	for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
	{
		FFoot& Foot = Feet[Side];
		FSLMotionResult::FFoot& Out = Result.Feet[Side];
		const int32 AnkleJoint = FSLMotionSkeleton::GetSide(ESLMotionJoint::FootL, Side);
		const int32 BallJoint = FSLMotionSkeleton::GetSide(ESLMotionJoint::BallL, Side);

		// Wohin die Aufnahme den Fuß haben will, mit angepasster Schrittlänge
		FVector Ankle = Result.Body.Location[AnkleJoint];
		FVector Ball = Result.Body.Location[BallJoint];
		const FVector Stride = FVector(Way * (FVector2D::DotProduct(FVector2D(Ball), Way) * (StrideFactor - 1.0)), Air01 * AirLiftCm);
		Ankle += Stride;
		Ball += Stride;
		const FVector BallWorld = Input.LocationCm + Yaw.RotateVector(Ball);
		const double ClipYawDeg = Input.YawDeg + GetFootYawDeg(Result.Body.Rotation[AnkleJoint]);

		Foot.AnchorCm += FVector2D(Input.BaseStepCm);
		if (Foot.bPlanted)
		{
			Foot.OffsetCm = Foot.AnchorCm - FVector2D(BallWorld);
			Foot.OffsetYawDeg = FMath::FindDeltaAngleDegrees(ClipYawDeg, Foot.AnchorYawDeg);
			const FFoot& Other = Feet[1 - Side];
			const double MaxOffsetCm = State == ESLMotionState::Stand ? Schema.StandFootOffsetCm : Schema.MaxFootOffsetCm;
			const double Reach = FMath::Max3(Foot.OffsetCm.Size() / MaxOffsetCm, FMath::Abs(Foot.OffsetYawDeg) / MaxFootTurnDeg, Foot.MissingCm / MaxMissingCm);
			if (Reach > (Other.Fix01 < 1.0 ? 2.0 : 1.0))
			{
				// Der Fuß steht zu weit weg: ein kurzer Schritt statt Rutschen. Möglichst nie beide zugleich.
				Foot.bPlanted = false;
				Foot.Fix01 = 0.0;
				Foot.FixOffsetCm = Foot.OffsetCm;
				Foot.FixOffsetYawDeg = Foot.OffsetYawDeg;
			}
		}
		double FixLiftCm = 0.0;
		if (Foot.Fix01 < 1.0)
		{
			Foot.Fix01 = FMath::Min(1.0, Foot.Fix01 + Input.DeltaTime / Schema.FixStepSec);
			const double Rest01 = 1.0 - FMath::SmoothStep(0.0, 1.0, Foot.Fix01);
			Foot.OffsetCm = Foot.FixOffsetCm * Rest01;
			Foot.OffsetYawDeg = Foot.FixOffsetYawDeg * Rest01;
			FixLiftCm = Schema.FixStepLiftCm * FMath::Sin(UE_DOUBLE_PI * Foot.Fix01);
		}
		else if (!Foot.bPlanted)
		{
			const double Rest01 = FMath::Pow(0.5, Input.DeltaTime / Schema.BlendHalfSec);
			Foot.OffsetCm *= Rest01;
			Foot.OffsetYawDeg *= Rest01;
		}

		// Hält der Übergang der Gelenke den Fuß noch hoch, obwohl er in der Aufnahme schon steht, senkt er sich schnell, aber ohne Sprung.
		const bool bContact = (Contacts & (1 << Side)) != 0;
		const double ClipLiftCm = FMath::Max(Ball.Z - FSLMotionSkeleton::BallCm, 0.0);
		const bool bSettles = bContact && Foot.Fix01 >= 1.0;
		Foot.LiftCm = bSettles ? FMath::Max(0.0, FMath::Min(ClipLiftCm, Foot.LiftCm - SettleCmPerSec * Input.DeltaTime)) : ClipLiftCm + FixLiftCm;
		if (Foot.bPlanted && !bContact)
		{
			Foot.bPlanted = false;
		}
		else if (!Foot.bPlanted && bSettles && Foot.LiftCm <= PlantLiftCm)
		{
			Foot.bPlanted = true;
			Foot.AnchorCm = FVector2D(BallWorld) + Foot.OffsetCm;
			Foot.AnchorYawDeg = ClipYawDeg + Foot.OffsetYawDeg;
		}

		// Der Fuß dreht sich um seinen Ballen.
		const FQuat Turn = MakeYaw(Foot.OffsetYawDeg);
		const FVector OffsetLocal = Yaw.UnrotateVector(FVector(Foot.OffsetCm, 0.0));
		Out.LiftCm = Foot.LiftCm;
		Out.Rotation = Turn * Result.Body.Rotation[AnkleJoint];
		Out.ToeRotation = Turn * Result.Body.Rotation[BallJoint];
		Out.AnkleCm = FVector(Ball.X, Ball.Y, FSLMotionSkeleton::BallCm + Foot.LiftCm) + Turn.RotateVector(Ankle - Ball) + OffsetLocal;
		Out.SoleCm = FVector(FVector2D(BallWorld) + Foot.OffsetCm, Input.LocationCm.Z);
		Out.bPlanted = Foot.bPlanted;
	}

	// Beide Beine müssen reichen: erst senkt sich der Körper etwas, den Rest macht die Ferse.
	double WantedDropCm = 0.0;
	for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
	{
		const FVector& Hip = Result.Body.Location[FSLMotionSkeleton::GetSide(ESLMotionJoint::ThighL, Side)];
		const FVector& Ankle = Result.Feet[Side].AnkleCm;
		const double HeightCm = FMath::Sqrt(FMath::Max(0.0, FMath::Square(MaxLegCm * Input.LegFactor) - FVector::DistSquared2D(Hip, Ankle)));
		WantedDropCm = FMath::Max(WantedDropCm, Hip.Z - Ankle.Z - HeightCm);
	}
	WantedDropCm = FMath::Min(WantedDropCm, MaxDropCm);
	DropCm += (WantedDropCm - DropCm) * (1.0 - FMath::Exp(-Input.DeltaTime / (WantedDropCm > DropCm ? DropSec : RiseSec)));
	for (FVector& Location : Result.Body.Location)
	{
		Location.Z -= DropCm;
	}
	for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
	{
		FSLMotionResult::FFoot& Out = Result.Feet[Side];
		const FVector& Hip = Result.Body.Location[FSLMotionSkeleton::GetSide(ESLMotionJoint::ThighL, Side)];
		Out.BallCm = Out.AnkleCm + Out.Rotation.RotateVector(FSLMotionSkeleton::GetOffset(static_cast<int32>(ESLMotionJoint::BallL)) * Input.LegFactor);
		Feet[Side].MissingCm = RollHeel(Hip, MaxLegCm * Input.LegFactor, Out);
	}
}

double FSLMotionPlayer::RollHeel(const FVector& Hip, double LegCm, FSLMotionResult::FFoot& Foot)
{
	const FVector& Ball = Foot.BallCm;
	const FVector ToHip = Hip - Ball;
	const FVector ToAnkle = Foot.AnkleCm - Ball;
	const FVector Axis = (ToAnkle ^ ToHip).GetSafeNormal();
	if (FVector::DistSquared(Hip, Foot.AnkleCm) <= FMath::Square(LegCm) || Axis.IsZero())
	{
		return 0.0;
	}
	// Dreieck aus Ballen, Fußgelenk und Hüfte: Bei diesem Winkel am Ballen reicht das Bein genau.
	const double HipCm = ToHip.Size();
	const double FootCm = ToAnkle.Size();
	const double NeededCos = (FMath::Square(HipCm) + FMath::Square(FootCm) - FMath::Square(LegCm)) / (2.0 * HipCm * FootCm);
	const double Needed = FMath::Acos(FMath::Clamp(NeededCos, -1.0, 1.0));
	const double Now = FMath::Acos(FMath::Clamp(FVector::DotProduct(ToHip, ToAnkle) / (HipCm * FootCm), -1.0, 1.0));
	const FQuat Roll(Axis, FMath::Clamp(Now - Needed, 0.0, FMath::DegreesToRadians(MaxHeelRollDeg)));
	Foot.AnkleCm = Ball + Roll.RotateVector(ToAnkle);
	Foot.Rotation = Roll * Foot.Rotation;
	return FMath::Max(0.0, FVector::Dist(Hip, Foot.AnkleCm) - LegCm);
}
