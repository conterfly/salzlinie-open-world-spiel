#include "SLLocomotionAnimInstance.h"

#include "Components/SkeletalMeshComponent.h"
#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLFootIKComponent.h"
#include "SLLocomotionAnimProxy.h"

namespace
{
	/** Darunter steht die Figur, in cm/s. */
	constexpr float StandSpeed = 3.0f;
}

USLLocomotionAnimInstance::USLLocomotionAnimInstance()
{
	LeftArm.UpperArm = TEXT("upperarm_l");
	LeftArm.LowerArm = TEXT("lowerarm_l");
	LeftArm.Hand = TEXT("hand_l");
	RightArm.UpperArm = TEXT("upperarm_r");
	RightArm.LowerArm = TEXT("lowerarm_r");
	RightArm.Hand = TEXT("hand_r");
}

FVector USLLocomotionAnimInstance::GetPalmLocation(int32 Side) const
{
	const USkeletalMeshComponent* const Mesh = GetSkelMeshComponent();
	const FSLArmBones& Arm = Side == 0 ? LeftArm : RightArm;
	const FVector Wrist = Mesh->GetSocketLocation(Arm.Hand);
	return Wrist + (Wrist - Mesh->GetSocketLocation(Arm.LowerArm)).GetSafeNormal() * FSLArmBones::PalmCm;
}

FAnimInstanceProxy* USLLocomotionAnimInstance::CreateAnimInstanceProxy()
{
	return new FSLLocomotionAnimProxy(this);
}

void USLLocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ASLCharacter* const Character = Cast<ASLCharacter>(TryGetPawnOwner());
	FSLLocomotionAnimProxy& Proxy = GetProxyOnGameThread<FSLLocomotionAnimProxy>();
	Proxy.SetFeet(Character != nullptr ? Character->GetFootIK() : nullptr);
	Proxy.SetPose(Character != nullptr ? Character->GetLocalPose() : nullptr, LeftArm, RightArm);
	if (Character != nullptr)
	{
		const USLCharacterMovement& Movement = *Character->GetSLMovement();
		VelocityCmPerSec = Movement.Velocity;
		BodyYawDeg = Character->GetActorRotation().Yaw;
		Gait = Movement.GetGait();
		bIsFalling = Movement.IsFalling();
	}
}

void USLLocomotionAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);

	Speed = static_cast<float>(VelocityCmPerSec.Size2D());
	bIsMoving = Speed > StandSpeed;
	if (bIsMoving)
	{
		// Im Stand bleibt die letzte Richtung, sonst springt der Blend Space beim Anhalten.
		Direction = static_cast<float>(FMath::FindDeltaAngleDegrees(BodyYawDeg, VelocityCmPerSec.Rotation().Yaw));
	}
}
