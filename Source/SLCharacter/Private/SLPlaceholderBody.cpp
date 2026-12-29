#include "SLPlaceholderBody.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/SLGroundTracks.h"
#include "Perf/SLTimingScope.h"
#include "SLCharacterCsv.h"
#include "SLCharacterMovement.h"
#include "SLFootIKComponent.h"
#include "SLLegMath.h"
#include "SLServices.h"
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

void USLPlaceholderBody::Show(USLFootIKComponent& InFootIK)
{
	FootIK = &InFootIK;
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
		return;
	}
	SL_TIMING_SCOPE(SLCharacter, PlaceholderBody, Animation);
	UpdateSteps(*Character, DeltaTime);
	FootIK->UpdateFeet(DeltaTime, Steps.GetFoot(0).Location, Steps.GetFoot(1).Location);
	Draw();
	LeavePrints(*Character);
}

void USLPlaceholderBody::LeavePrints(const ACharacter& Character)
{
	const auto* const Movement = Cast<USLCharacterMovement>(Character.GetCharacterMovement());
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const bool bPlanted = Steps.GetFoot(Index).bPlanted;
		if (bPlanted && !bWasPlanted[Index] && Movement != nullptr)
		{
			constexpr float SoleCm = 30.0f;
			FSLFootprint Print;
			Print.Place = Soles[Index];
			Print.Forward = FRotator(0.0, Steps.GetFoot(Index).YawDeg, 0.0).Vector();
			Print.LengthCm = SoleCm;
			Print.SinkCm = Movement->GetSinkCm();
			Print.bLeft = Index == 0;
			Print.Owner = GetOwner();
			USLServices::Find<ISLGroundTracks>(this)->AddFootprint(Print, Movement->GetSurface());
		}
		bWasPlanted[Index] = bPlanted;
	}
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
	FBody Body = GetWalkingBody(*Character);
	if (bPosed)
	{
		ApplyPose(Body);
		LeanToHands(Body);
	}
	HipsLocation = Body.Hips;
	DrawLegs(Body);
	DrawUpperBody(Body);
}

USLPlaceholderBody::FBody USLPlaceholderBody::GetWalkingBody(const ACharacter& Character) const
{
	const FSLFootPlacement& Placement = FootIK->GetPlacement();
	const FVector Base = Character.GetCharacterMovement()->GetActorFeetLocation();
	FBody Body;
	Body.Pace01 = FMath::Clamp(Character.GetVelocity().Size2D() / SprintCmPerSec, 0.0, 1.0);
	Body.Pelvis = FQuat(FVector::UpVector, FMath::DegreesToRadians(Character.GetActorRotation().Yaw));
	Body.Chest = Body.Pelvis * FRotator(-SprintLeanDeg * Body.Pace01, 0.0, 0.0).Quaternion();
	Body.Hips = Base + FVector(0.0, 0.0, HipHeightCm - SprintDropCm * Body.Pace01 + Placement.PelvisCm);
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FSLFootStep& Step = Steps.GetFoot(Index);
		Body.Soles[Index] = FVector(Step.Location.X, Step.Location.Y, Base.Z + Placement.GroundCm[Index] + Step.LiftCm);
		Body.SoleNormals[Index] = Placement.Normal[Index];
		Body.Toes[Index] = FRotator(0.0, Step.YawDeg, 0.0).Vector();

		// Die Hüfte sinkt, bis beide Beine reichen.
		const FVector Hip = Body.Hips + Body.Pelvis.RotateVector(FVector(0.0, Index == 0 ? -HipSideCm : HipSideCm, 0.0));
		const FVector Ankle = Body.Soles[Index] + Body.SoleNormals[Index] * AnkleHeightCm;
		Body.Hips.Z = FMath::Min(Body.Hips.Z, FSLLegMath::GetMaxHipHeightCm(Hip, Ankle, ThighCm, ShinCm));
	}
	return Body;
}

void USLPlaceholderBody::ApplyPose(FBody& Body) const
{
	Body.Hips = FMath::Lerp(Body.Hips, Pose.Hips, Pose.Hips01);
	Body.Pelvis = FQuat::Slerp(Body.Pelvis, Pose.HipsRotation, Pose.Hips01);
	Body.Chest = FQuat::Slerp(Body.Chest, Pose.HipsRotation * FRotator(-Pose.LeanDeg, 0.0, 0.0).Quaternion(), Pose.Hips01);
	const FVector Up = Pose.HipsRotation.GetUpVector();
	const FVector Forward = Pose.HipsRotation.GetForwardVector();
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		Body.Soles[Index] = FMath::Lerp(Body.Soles[Index], Pose.Feet[Index], Pose.Feet01);
		Body.SoleNormals[Index] = FMath::Lerp(Body.SoleNormals[Index], Up, Pose.Feet01).GetSafeNormal(UE_SMALL_NUMBER, Up);
		Body.Toes[Index] = FMath::Lerp(Body.Toes[Index], Forward, Pose.Feet01).GetSafeNormal(UE_SMALL_NUMBER, Forward);
	}
}

void USLPlaceholderBody::LeanToHands(FBody& Body) const
{
	constexpr int32 StepCount = 10;
	constexpr double ReachCm = (UpperArmCm + LowerArmCm) * ArmStretch01;
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const FVector& Target = Pose.Hands[Index];
		const FVector LocalShoulder(0.0, Index == 0 ? -ShoulderSideCm : ShoulderSideCm, ShoulderHeightCm);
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
		const FSLLegMath::FPose Leg = FSLLegMath::Solve(Hip, Body.Soles[Index] + Normal * AnkleHeightCm, Toes, ThighCm, ShinCm);
		Soles[Index] = Leg.Ankle - Normal * AnkleHeightCm;

		SetLimb(Thigh + Index, Hip, Leg.Knee, 15.0);
		SetLimb(Shin + Index, Leg.Knee, Leg.Ankle, 11.0);
		const FQuat ShoeRotation = FRotationMatrix::MakeFromZX(Normal, Toes).ToQuat();
		SetBlock(Shoe + Index, Soles[Index] + ShoeRotation.RotateVector(FVector(5.0, 0.0, 4.0)), ShoeRotation, FVector(27.0, 10.0, 8.0));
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
	SetBlock(Head, FromHips(2.0, 0.0, 76.0), Body.Pelvis, FVector(21.0, 18.0, 25.0));

	// Die Arme schwingen gegen die Beine. Je schneller, desto weiter und mit stärker gebeugtem Ellenbogen.
	const double SwingDeg = FMath::Lerp(4.0, 50.0, Body.Pace01);
	const double ElbowDeg = FMath::Lerp(12.0, 85.0, Body.Pace01);
	for (int32 Index = 0; Index < FSLBodyPose::SideCount; ++Index)
	{
		const double Side = Index == 0 ? -1.0 : 1.0;
		const double ArmDeg = Side * SwingDeg * FMath::Cos(UE_DOUBLE_TWO_PI * Steps.GetPhase01());
		const auto GetDirection = [&Body](double AngleDeg)
		{
			// 0 Grad hängt nach unten, positive Winkel zeigen nach vorn.
			const double Angle = FMath::DegreesToRadians(AngleDeg);
			return Body.Chest.RotateVector(FVector(FMath::Sin(Angle), 0.0, -FMath::Cos(Angle)));
		};
		const FVector Shoulder = FromHips(0.0, Side * ShoulderSideCm, ShoulderHeightCm);
		FVector Elbow = Shoulder + GetDirection(ArmDeg) * UpperArmCm;
		Hands[Index] = Elbow + GetDirection(ArmDeg + ElbowDeg) * LowerArmCm;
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
