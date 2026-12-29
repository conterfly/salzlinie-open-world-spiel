#include "SLPlaceholderBody.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perf/SLTimingScope.h"
#include "SLCharacterCsv.h"
#include "SLFootIKComponent.h"
#include "SLLegMath.h"
#include "SLMotionComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// Maße der Puppe für eine Kapsel von 1,8 m
	constexpr double AnkleHeightCm = 8.0;
	constexpr double ThighCm = 43.0;
	constexpr double ShinCm = 42.0;
	constexpr double HipSideCm = 9.0;

	/** Hüfte im Stand, die Knie sind dabei leicht gebeugt. */
	constexpr double HipHeightCm = 91.0;

	/** So viel tiefer läuft die Hüfte im Sprint. */
	constexpr double SprintDropCm = 7.0;

	/** Ballen vor dem Fußgelenk */
	constexpr double BallForwardCm = 14.0;

	/** Mitte des Kopfs über der Hüfte und über seinem Gelenk */
	constexpr double HeadHeightCm = 76.0;
	constexpr double HeadCenterCm = 9.0;

	constexpr double ShoulderHeightCm = 55.0;
	constexpr double ShoulderSideCm = 23.0;
	constexpr double UpperArmCm = 29.0;

	/** Vom Ellenbogen bis zur Mitte der Handfläche. */
	constexpr double LowerArmCm = 33.0;

	/** So weit beugt sich der Oberkörper höchstens, um etwas zu greifen. */
	constexpr double MaxReachLeanDeg = 60.0;

	/** Ein ganz gestreckter Arm sieht steif aus. */
	constexpr double ArmStretch01 = 0.97;

	/** Ab diesem Tempo ist die Haltung die eines Sprinters. */
	constexpr double SprintCmPerSec = 650.0;
	constexpr double SprintLeanDeg = 12.0;
}

USLPlaceholderBody::USLPlaceholderBody()
{
	// Tick, weil die Puppe ihre Haltung selbst rechnet. Mit einem Skelett bleibt er aus.
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	CubeMesh = Cube.Object;
	SphereMesh = Sphere.Object;
	CylinderMesh = Cylinder.Object;
}

void USLPlaceholderBody::Show(USLFootIKComponent& InFootIK, USLMotionComponent& InMotion)
{
	FootIK = &InFootIK;
	Motion = &InMotion;
	SetComponentTickEnabled(true);
	if (!Parts.IsEmpty())
	{
		return;
	}
	for (int32 Part = 0; Part < PartCount; ++Part)
	{
		const bool bIsBlock = Part == Torso || Part == Pelvis || Part == Shoe || Part == Shoe + 1;
		Parts.Add(AddPart(Part == Head ? SphereMesh : bIsBlock ? CubeMesh : CylinderMesh));
	}
}

UStaticMeshComponent* USLPlaceholderBody::AddPart(UStaticMesh* Mesh)
{
	UStaticMeshComponent* const Component = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetGenerateOverlapEvents(false);
	Component->SetCanEverAffectNavigation(false);
	// Jedes Teil bekommt seine Lage direkt in der Welt, sonst würde es mit der Kapsel ein zweites Mal bewegt.
	Component->SetAbsolute(true, true, true);
	Component->SetupAttachment(this);
	Component->RegisterComponent();
	return Component;
}

void USLPlaceholderBody::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	if (Character == nullptr || FootIK == nullptr || DeltaTime <= 0.0f)
	{
		return;
	}
	if (bPosed && Pose.Hips01 >= 1.0 && Pose.Feet01 >= 1.0)
	{
		// Die ganze Haltung ist vorgegeben, z. B. am Steuer. Danach beginnen die Schritte neu.
		bStarted = false;
		Player.Reset();
		return;
	}
	SL_TIMING_SCOPE(SLCharacter, PlaceholderBody, Animation);
	const bool bWasPlaying = bPlays;
	bPlays = Motion->IsReady();
	FSLFootContact Contacts[FSLStepCycle::FootCount];
	if (bPlays)
	{
		if (!bWasPlaying)
		{
			Player.Reset();
		}
		FSLMotionInput Input;
		Motion->MakeInput(DeltaTime, 1.0, Input);
		const FSLMotionResult& Result = Player.Advance(Input);
		FootIK->UpdateFeet(DeltaTime, Result.Feet[0].SoleCm, Result.Feet[1].SoleCm);
		for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
		{
			Contacts[Index] = Result.GetContact(Index, Input);
		}
		bStarted = false;
	}
	else
	{
		UpdateSteps(*Character, DeltaTime);
		FootIK->UpdateFeet(DeltaTime, Steps.GetFoot(0).Location, Steps.GetFoot(1).Location);
		for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
		{
			const FSLFootStep& Step = Steps.GetFoot(Index);
			Contacts[Index] = { Step.Location, Step.YawDeg, Step.bPlanted };
		}
	}
	Draw();
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		Contacts[Index].Location.Z = Soles[Index].Z;
	}
	FootIK->LeavePrints(Contacts);
}

void USLPlaceholderBody::SetPose(const FSLBodyPose& NewPose)
{
	Pose = NewPose;
	bPosed = true;
	if (IsShown())
	{
		SL_TIMING_SCOPE(SLCharacter, PlaceholderBody, Animation);
		Draw();
	}
}

void USLPlaceholderBody::ClearPose()
{
	bPosed = false;
}

void USLPlaceholderBody::UpdateSteps(const ACharacter& Character, double DeltaTime)
{
	const UCharacterMovementComponent& Movement = *Character.GetCharacterMovement();
	FSLStepInput Input;
	Input.Location = Movement.GetActorFeetLocation();
	Input.VelocityCmPerSec = Movement.Velocity;
	Input.BaseStep = Movement.GetImpartedMovementBaseVelocity() * DeltaTime;
	Input.YawDeg = Character.GetActorRotation().Yaw;
	Input.bInAir = !Movement.IsMovingOnGround();
	if (!bStarted || FVector::DistSquared(Input.Location, LastLocation) > FMath::Square(FSLFootPlacement::TeleportCm))
	{
		Steps.Reset(Input);
		bStarted = true;
	}
	LastLocation = Input.Location;
	Steps.Advance(DeltaTime, Input);
}

void USLPlaceholderBody::Draw()
{
	const ACharacter* const Character = Cast<ACharacter>(GetOwner());
	if (Character == nullptr)
	{
		return;
	}
	FBody Body = bPlays ? GetPlayedBody(*Character) : GetWalkingBody(*Character);
	if (bPosed)
	{
		ApplyPose(Body);
		LeanToHands(Body);
		// Der Kopf macht das Vorbeugen nicht mit. Beim Abrollen ist er dadurch eingezogen.
		Body.HeadRotation = FQuat::Slerp(Body.HeadRotation, Body.Chest.Inverse() * Body.Pelvis, Pose.Hips01);
	}
	HipsLocation = Body.Hips;
	DrawLegs(Body);
	DrawUpperBody(Body);
}

USLPlaceholderBody::FBody USLPlaceholderBody::GetWalkingBody(const ACharacter& Character) const
{
	const FSLFootPlacement& Placement = FootIK->GetPlacement();
	const FVector Base = Character.GetCharacterMovement()->GetActorFeetLocation();
	// 0 im Stand, 1 im Sprint
	const double Pace01 = FMath::Clamp(Character.GetVelocity().Size2D() / SprintCmPerSec, 0.0, 1.0);
	FBody Body;
	Body.Pelvis = FQuat(FVector::UpVector, FMath::DegreesToRadians(Character.GetActorRotation().Yaw));
	Body.Chest = Body.Pelvis * FRotator(-SprintLeanDeg * Pace01, 0.0, 0.0).Quaternion();
	Body.Hips = Base + FVector(0.0, 0.0, HipHeightCm - SprintDropCm * Pace01 + Placement.PelvisCm);
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FSLFootStep& Step = Steps.GetFoot(Index);
		Body.Soles[Index] = FVector(Step.Location.X, Step.Location.Y, Base.Z + Placement.GroundCm[Index] + Step.LiftCm);
		Body.SoleNormals[Index] = Placement.Normal[Index];
		Body.Toes[Index] = Body.Knees[Index] = FRotator(0.0, Step.YawDeg, 0.0).Vector();
	}
	LowerHips(Body);

	// Die Arme schwingen gegen die Beine. Je schneller, desto weiter und mit stärker gebeugtem Ellenbogen.
	Body.Head = FVector(2.0, 0.0, HeadHeightCm);
	Body.HeadRotation = Body.Chest.Inverse() * Body.Pelvis;
	const double SwingDeg = FMath::Lerp(4.0, 50.0, Pace01);
	const double ElbowDeg = FMath::Lerp(12.0, 85.0, Pace01);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const double Side = Index == 0 ? -1.0 : 1.0;
		const double ArmDeg = Side * SwingDeg * FMath::Cos(UE_DOUBLE_TWO_PI * Steps.GetPhase01());
		const auto GetDirection = [](double AngleDeg)
		{
			// 0 Grad hängt nach unten, positive Winkel zeigen nach vorn.
			const double Angle = FMath::DegreesToRadians(AngleDeg);
			return FVector(FMath::Sin(Angle), 0.0, -FMath::Cos(Angle));
		};
		Body.Shoulders[Index] = FVector(0.0, Side * ShoulderSideCm, ShoulderHeightCm);
		Body.Elbows[Index] = Body.Shoulders[Index] + GetDirection(ArmDeg) * UpperArmCm;
		Body.Palms[Index] = Body.Elbows[Index] + GetDirection(ArmDeg + ElbowDeg) * LowerArmCm;
	}
	return Body;
}

USLPlaceholderBody::FBody USLPlaceholderBody::GetPlayedBody(const ACharacter& Character) const
{
	using EJoint = ESLMotionJoint;
	const FSLFootPlacement& Placement = FootIK->GetPlacement();
	const FSLMotionResult& Result = Player.GetResult();
	const FTransform ToWorld(FQuat(FVector::UpVector, FMath::DegreesToRadians(Character.GetActorRotation().Yaw)), Character.GetCharacterMovement()->GetActorFeetLocation());
	const auto GetJoint = [&Result, &ToWorld](int32 Joint) { return ToWorld.TransformPosition(Result.Body.Location[Joint]); };
	const auto GetRotation = [&Result, &ToWorld](EJoint Joint) { return ToWorld.GetRotation() * Result.Body.Rotation[static_cast<int32>(Joint)]; };

	FBody Body;
	const FVector OldHips = (GetJoint(static_cast<int32>(EJoint::ThighL)) + GetJoint(static_cast<int32>(EJoint::ThighR))) / 2.0;
	Body.Hips = OldHips + FVector(0.0, 0.0, Placement.PelvisCm);
	Body.Pelvis = GetRotation(EJoint::Pelvis);
	Body.Chest = FRotationMatrix::MakeFromZX(GetJoint(static_cast<int32>(EJoint::Neck)) - OldHips, GetRotation(EJoint::Spine3).GetForwardVector()).ToQuat();
	const auto ToChest = [&Body, &OldHips](const FVector& Location) { return Body.Chest.UnrotateVector(Location - OldHips); };

	Body.HeadRotation = Body.Chest.Inverse() * GetRotation(EJoint::Head);
	Body.Head = ToChest(GetJoint(static_cast<int32>(EJoint::Head))) + Body.HeadRotation.RotateVector(FVector(2.0, 0.0, HeadCenterCm));
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FSLMotionResult::FFoot& Foot = Result.Feet[Index];
		const FVector& Normal = Placement.Normal[Index];
		const FQuat Rotation = FQuat::FindBetweenNormals(FVector::UpVector, Normal) * ToWorld.GetRotation() * Foot.Rotation;
		Body.SoleNormals[Index] = Rotation.GetUpVector();
		Body.Toes[Index] = Rotation.GetForwardVector();

		// Am Hang kippt der Fuß um den Ballen, nur der steht sicher auf dem Boden.
		const FVector Contact = ToWorld.TransformPosition(Foot.BallCm) + FVector(0.0, 0.0, Placement.GroundCm[Index] - FSLMotionSkeleton::BallCm);
		Body.Soles[Index] = Contact + Normal * FSLMotionSkeleton::BallCm - Body.Toes[Index] * BallForwardCm - Body.SoleNormals[Index] * FSLMotionSkeleton::BallCm;

		// Bei gestrecktem Bein zeigt das Knie nach vorn.
		const FVector Hip = GetJoint(FSLMotionSkeleton::GetSide(EJoint::ThighL, Index));
		const FVector Knee = GetJoint(FSLMotionSkeleton::GetSide(EJoint::CalfL, Index));
		const FVector Ankle = GetJoint(FSLMotionSkeleton::GetSide(EJoint::FootL, Index));
		Body.Knees[Index] = Knee - (Hip + Ankle) / 2.0 + Body.Pelvis.GetForwardVector();
	}
	LowerHips(Body);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector Wrist = GetJoint(FSLMotionSkeleton::GetSide(EJoint::HandL, Index));
		const FVector Elbow = GetJoint(FSLMotionSkeleton::GetSide(EJoint::LowerArmL, Index));
		Body.Shoulders[Index] = ToChest(GetJoint(FSLMotionSkeleton::GetSide(EJoint::UpperArmL, Index)));
		Body.Elbows[Index] = ToChest(Elbow);
		Body.Palms[Index] = ToChest(Elbow + (Wrist - Elbow).GetSafeNormal() * LowerArmCm);
	}
	return Body;
}

void USLPlaceholderBody::LowerHips(FBody& Body)
{
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FVector Hip = Body.Hips + Body.Pelvis.RotateVector(FVector(0.0, Index == 0 ? -HipSideCm : HipSideCm, 0.0));
		const FVector Ankle = Body.Soles[Index] + Body.SoleNormals[Index] * AnkleHeightCm;
		Body.Hips.Z -= FMath::Max(0.0, Hip.Z - FSLLegMath::GetMaxHipHeightCm(Hip, Ankle, ThighCm, ShinCm));
	}
}

void USLPlaceholderBody::ApplyPose(FBody& Body) const
{
	Body.Hips = FMath::Lerp(Body.Hips, Pose.Hips, Pose.Hips01);
	Body.Pelvis = FQuat::Slerp(Body.Pelvis, Pose.HipsRotation, Pose.Hips01);
	Body.Chest = FQuat::Slerp(Body.Chest, Pose.HipsRotation * FRotator(-Pose.LeanDeg, 0.0, 0.0).Quaternion(), Pose.Hips01);

	// Von der Laufhaltung zur Grundhaltung, sonst fehlen den Armen am Ziel ein paar Zentimeter.
	Body.Head = FMath::Lerp(Body.Head, FVector(2.0, 0.0, HeadHeightCm), Pose.Hips01);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector Shoulder(0.0, Index == 0 ? -ShoulderSideCm : ShoulderSideCm, ShoulderHeightCm);
		Body.Shoulders[Index] = FMath::Lerp(Body.Shoulders[Index], Shoulder, Pose.Hips01);
		Body.Elbows[Index] = FMath::Lerp(Body.Elbows[Index], Shoulder - FVector(0.0, 0.0, UpperArmCm), Pose.Hips01);
		Body.Palms[Index] = FMath::Lerp(Body.Palms[Index], Shoulder - FVector(0.0, 0.0, UpperArmCm + LowerArmCm), Pose.Hips01);
	}

	const FVector Up = Pose.HipsRotation.GetUpVector();
	const FVector Forward = Pose.HipsRotation.GetForwardVector();
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		Body.Soles[Index] = FMath::Lerp(Body.Soles[Index], Pose.Feet[Index], Pose.Feet01);
		Body.SoleNormals[Index] = FMath::Lerp(Body.SoleNormals[Index], Up, Pose.Feet01).GetSafeNormal(UE_SMALL_NUMBER, Up);
		Body.Toes[Index] = FMath::Lerp(Body.Toes[Index], Forward, Pose.Feet01).GetSafeNormal(UE_SMALL_NUMBER, Forward);
		Body.Knees[Index] = FMath::Lerp(Body.Knees[Index], Forward, Pose.Feet01).GetSafeNormal(UE_SMALL_NUMBER, Forward);
	}
}

void USLPlaceholderBody::LeanToHands(FBody& Body) const
{
	constexpr int32 StepCount = 10;
	constexpr double ReachCm = (UpperArmCm + LowerArmCm) * ArmStretch01;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector& Target = Pose.Hands[Index];
		const FVector& LocalShoulder = Body.Shoulders[Index];
		const auto GetDistanceCm = [&Body, &Target, &LocalShoulder](const FQuat& Chest)
		{
			return FVector::Dist(Body.Hips + Chest.RotateVector(LocalShoulder), Target);
		};
		const FVector Axis = (Body.Chest.GetUpVector() ^ (Target - Body.Hips)).GetSafeNormal();
		if (Pose.Hands01[Index] <= 0.0 || GetDistanceCm(Body.Chest) <= ReachCm || Axis.IsZero())
		{
			continue;
		}
		// Kleinster Winkel, bei dem der Arm reicht
		double TooSmallDeg = 0.0;
		double AngleDeg = MaxReachLeanDeg;
		for (int32 Step = 0; Step < StepCount; ++Step)
		{
			const double MiddleDeg = (TooSmallDeg + AngleDeg) / 2.0;
			const bool bReaches = GetDistanceCm(FQuat(Axis, FMath::DegreesToRadians(MiddleDeg)) * Body.Chest) <= ReachCm;
			(bReaches ? AngleDeg : TooSmallDeg) = MiddleDeg;
		}
		Body.Chest = FQuat(Axis, FMath::DegreesToRadians(AngleDeg * Pose.Hands01[Index])) * Body.Chest;
	}
}

void USLPlaceholderBody::DrawLegs(const FBody& Body)
{
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FVector Hip = Body.Hips + Body.Pelvis.RotateVector(FVector(0.0, Index == 0 ? -HipSideCm : HipSideCm, 0.0));
		const FVector& Normal = Body.SoleNormals[Index];
		const FVector& Toes = Body.Toes[Index];
		const FSLLegMath::FPose Leg = FSLLegMath::Solve(Hip, Body.Soles[Index] + Normal * AnkleHeightCm, Body.Knees[Index], ThighCm, ShinCm);
		const FVector Sole = Leg.Ankle - Normal * AnkleHeightCm;
		// Mit Aufnahmen steht der Fuß auf dem Ballen, auch wenn die Ferse abhebt.
		const FVector Ball = Sole + Toes * BallForwardCm + Normal * FSLMotionSkeleton::BallCm;
		Soles[Index] = bPlays ? Ball - FootIK->GetPlacement().Normal[Index] * FSLMotionSkeleton::BallCm : Sole;

		SetLimb(Thigh + Index, Hip, Leg.Knee, 15.0);
		SetLimb(Shin + Index, Leg.Knee, Leg.Ankle, 11.0);
		const FQuat ShoeRotation = FRotationMatrix::MakeFromZX(Normal, Toes).ToQuat();
		SetBlock(Shoe + Index, Sole + ShoeRotation.RotateVector(FVector(5.0, 0.0, 4.0)), ShoeRotation, FVector(27.0, 10.0, 8.0));
	}
}

void USLPlaceholderBody::DrawUpperBody(const FBody& Body)
{
	const auto FromHips = [&Body](double ForwardCm, double RightCm, double UpCm)
	{
		return Body.Hips + Body.Chest.RotateVector(FVector(ForwardCm, RightCm, UpCm));
	};
	SetBlock(Pelvis, FromHips(0.0, 0.0, 3.0), Body.Chest, FVector(21.0, 34.0, 18.0));
	SetBlock(Torso, FromHips(0.0, 0.0, 36.0), Body.Chest, FVector(22.0, 40.0, 48.0));
	SetBlock(Head, Body.Hips + Body.Chest.RotateVector(Body.Head), Body.Chest * Body.HeadRotation, FVector(21.0, 18.0, 25.0));
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const double Side = Index == 0 ? -1.0 : 1.0;
		const FVector Shoulder = Body.Hips + Body.Chest.RotateVector(Body.Shoulders[Index]);
		FVector Elbow = Body.Hips + Body.Chest.RotateVector(Body.Elbows[Index]);
		Hands[Index] = Body.Hips + Body.Chest.RotateVector(Body.Palms[Index]);
		if (bPosed && Pose.Hands01[Index] > 0.0)
		{
			// Ein Arm ist gebaut wie ein Bein. Der Ellenbogen zeigt nach unten und etwas nach außen.
			const FVector ElbowDirection = Body.Chest.RotateVector(FVector(-0.3, Side * 0.5, -1.0));
			const FVector Target = FMath::Lerp(Hands[Index], Pose.Hands[Index], Pose.Hands01[Index]);
			const FSLLegMath::FPose Arm = FSLLegMath::Solve(Shoulder, Target, ElbowDirection, UpperArmCm, LowerArmCm);
			Elbow = Arm.Knee;
			Hands[Index] = Arm.Ankle;
		}
		SetLimb(UpperArm + Index, Shoulder, Elbow, 9.0);
		SetLimb(LowerArm + Index, Elbow, Hands[Index], 8.0);
	}
}

void USLPlaceholderBody::SetBlock(int32 Part, const FVector& Center, const FQuat& Rotation, const FVector& SizeCm)
{
	// Alle Grundformen der Engine sind 100 cm groß und haben ihren Ursprung in der Mitte.
	Parts[Part]->SetWorldTransform(FTransform(Rotation, Center, SizeCm / 100.0));
}

void USLPlaceholderBody::SetLimb(int32 Part, const FVector& From, const FVector& To, double ThicknessCm)
{
	const FVector Way = To - From;
	SetBlock(Part, From + Way / 2.0, FRotationMatrix::MakeFromZ(Way).ToQuat(), FVector(ThicknessCm, ThicknessCm, Way.Size()));
}
