#include "SLPlaceholderBody.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SLCharacterCsv.h"
#include "SLFootIKComponent.h"
#include "SLLegMath.h"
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
	CSV_SCOPED_TIMING_STAT(SLCharacter, PlaceholderBody);
	UpdateSteps(*Character, DeltaTime);
	FootIK->UpdateFeet(DeltaTime, Steps.GetFoot(0).Location, Steps.GetFoot(1).Location);

	FBody Body;
	Body.Pace01 = FMath::Clamp(Character->GetVelocity().Size2D() / SprintCmPerSec, 0.0, 1.0);
	Body.Yaw = FQuat(FVector::UpVector, FMath::DegreesToRadians(Character->GetActorRotation().Yaw));
	Body.Chest = Body.Yaw * FRotator(-SprintLeanDeg * Body.Pace01, 0.0, 0.0).Quaternion();
	UpdateLegs(*Character, Body);
	UpdateUpperBody(Body);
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

void USLPlaceholderBody::UpdateLegs(const ACharacter& Character, FBody& Body)
{
	const FSLFootPlacement& Placement = FootIK->GetPlacement();
	const FVector Base = Character.GetCharacterMovement()->GetActorFeetLocation();
	Body.Hips = Base + FVector(0.0, 0.0, HipHeightCm - SprintDropCm * Body.Pace01 + Placement.PelvisCm);

	FVector Hips[FSLStepCycle::FootCount];
	FVector Ankles[FSLStepCycle::FootCount];
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const FSLFootStep& Step = Steps.GetFoot(Index);
		const FVector Sole(Step.Location.X, Step.Location.Y, Base.Z + Placement.GroundCm[Index] + Step.LiftCm);
		Hips[Index] = Body.Hips + Body.Yaw.RotateVector(FVector(0.0, Index == 0 ? -HipSideCm : HipSideCm, 0.0));
		Ankles[Index] = Sole + Placement.Normal[Index] * AnkleHeightCm;
		// Die Hüfte sinkt, bis beide Beine reichen.
		Body.Hips.Z = FMath::Min(Body.Hips.Z, FSLLegMath::GetMaxHipHeightCm(Hips[Index], Ankles[Index], ThighCm, ShinCm));
	}

	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		Hips[Index].Z = Body.Hips.Z;
		const FVector& Normal = Placement.Normal[Index];
		const FVector Toes = FRotator(0.0, Steps.GetFoot(Index).YawDeg, 0.0).Vector();
		const FSLLegMath::FPose Leg = FSLLegMath::Solve(Hips[Index], Ankles[Index], Toes, ThighCm, ShinCm);
		Soles[Index] = Leg.Ankle - Normal * AnkleHeightCm;

		SetLimb(Thigh + Index, Hips[Index], Leg.Knee, 15.0);
		SetLimb(Shin + Index, Leg.Knee, Leg.Ankle, 11.0);
		const FQuat ShoeRotation = FRotationMatrix::MakeFromZX(Normal, Toes).ToQuat();
		SetBlock(Shoe + Index, Soles[Index] + ShoeRotation.RotateVector(FVector(5.0, 0.0, 4.0)), ShoeRotation, FVector(27.0, 10.0, 8.0));
	}
}

void USLPlaceholderBody::UpdateUpperBody(const FBody& Body)
{
	const auto FromHips = [&Body](double ForwardCm, double RightCm, double UpCm)
	{
		return Body.Hips + Body.Chest.RotateVector(FVector(ForwardCm, RightCm, UpCm));
	};
	SetBlock(Pelvis, FromHips(0.0, 0.0, 3.0), Body.Chest, FVector(21.0, 34.0, 18.0));
	SetBlock(Torso, FromHips(0.0, 0.0, 36.0), Body.Chest, FVector(22.0, 40.0, 48.0));
	SetBlock(Head, FromHips(2.0, 0.0, 76.0), Body.Yaw, FVector(21.0, 18.0, 25.0));

	// Die Arme schwingen gegen die Beine. Je schneller, desto weiter und mit stärker gebeugtem Ellenbogen.
	const double SwingDeg = FMath::Lerp(4.0, 50.0, Body.Pace01);
	const double ElbowDeg = FMath::Lerp(12.0, 85.0, Body.Pace01);
	for (int32 Index = 0; Index < FSLStepCycle::FootCount; ++Index)
	{
		const double Side = Index == 0 ? -1.0 : 1.0;
		const double ArmDeg = Side * SwingDeg * FMath::Cos(UE_DOUBLE_TWO_PI * Steps.GetPhase01());
		const auto GetDirection = [&Body](double AngleDeg)
		{
			// 0 Grad hängt nach unten, positive Winkel zeigen nach vorn.
			const double Angle = FMath::DegreesToRadians(AngleDeg);
			return Body.Chest.RotateVector(FVector(FMath::Sin(Angle), 0.0, -FMath::Cos(Angle)));
		};
		const FVector Shoulder = FromHips(0.0, Side * 23.0, 55.0);
		const FVector Elbow = Shoulder + GetDirection(ArmDeg) * 29.0;
		SetLimb(UpperArm + Index, Shoulder, Elbow, 9.0);
		SetLimb(LowerArm + Index, Elbow, Elbow + GetDirection(ArmDeg + ElbowDeg) * 33.0, 8.0);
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
