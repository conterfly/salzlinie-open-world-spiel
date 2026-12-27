#include "SLLocomotionAnimInstance.h"

#include "SLCharacter.h"
#include "SLCharacterMovement.h"
#include "SLFootIKComponent.h"
#include "SLLocomotionAnimProxy.h"

namespace
{
	/** Darunter steht die Figur, in cm/s. */
	constexpr float StandSpeed = 3.0f;
}

FAnimInstanceProxy* USLLocomotionAnimInstance::CreateAnimInstanceProxy()
{
	return new FSLLocomotionAnimProxy(this);
}

void USLLocomotionAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ASLCharacter* const Character = Cast<ASLCharacter>(TryGetPawnOwner());
	GetProxyOnGameThread<FSLLocomotionAnimProxy>().SetFeet(Character != nullptr ? Character->GetFootIK() : nullptr);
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
