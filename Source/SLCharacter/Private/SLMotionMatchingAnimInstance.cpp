#include "SLMotionMatchingAnimInstance.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Perf/SLTimingScope.h"
#include "ReferenceSkeleton.h"
#include "SLCharacter.h"
#include "SLCharacterCsv.h"
#include "SLFootIKComponent.h"
#include "SLLog.h"
#include "SLMotionAnimProxy.h"
#include "SLMotionComponent.h"

FAnimInstanceProxy* USLMotionMatchingAnimInstance::CreateAnimInstanceProxy()
{
	return new FSLMotionAnimProxy(this);
}

void USLMotionMatchingAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	LegFactor = MeasureLegs();
	Player.Reset();
}

double USLMotionMatchingAnimInstance::MeasureLegs() const
{
	const USkeletalMeshComponent* const Component = GetSkelMeshComponent();
	const USkeletalMesh* const Mesh = Component != nullptr ? Component->GetSkeletalMeshAsset() : nullptr;
	if (Mesh == nullptr)
	{
		return 1.0;
	}
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	const int32 Calf = Skeleton.FindBoneIndex(FSLMotionSkeleton::GetBoneName(static_cast<int32>(ESLMotionJoint::CalfL), false));
	const int32 Foot = Skeleton.FindBoneIndex(FSLMotionSkeleton::GetBoneName(static_cast<int32>(ESLMotionJoint::FootL), false));
	if (Calf == INDEX_NONE || Foot == INDEX_NONE)
	{
		UE_LOG(LogSLCharacter, Error, TEXT("%s hat keine Knochen calf_l und foot_l, die Aufnahmen passen nicht"), *Mesh->GetName());
		return 1.0;
	}
	const double LegCm = Skeleton.GetRefBonePose()[Calf].GetTranslation().Size() + Skeleton.GetRefBonePose()[Foot].GetTranslation().Size();
	return LegCm / (FSLMotionSkeleton::ThighCm + FSLMotionSkeleton::CalfCm);
}

void USLMotionMatchingAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const ASLCharacter* const Character = Cast<ASLCharacter>(TryGetPawnOwner());
	const bool bWasPlaying = bPlays;
	bPlays = Character != nullptr && Character->GetMotion()->IsReady() && DeltaSeconds > 0.0f;
	GetProxyOnGameThread<FSLMotionAnimProxy>().SetMotion(bPlays ? &Player.GetResult() : nullptr, LegFactor);
	if (!bPlays)
	{
		return;
	}
	const FSLBodyPose* const Pose = Character->GetLocalPose();
	if (!bWasPlaying || (Pose != nullptr && Pose->Hips01 >= 1.0 && Pose->Feet01 >= 1.0))
	{
		Player.Reset();
	}
	else
	{
		// Haltung aus dem letzten Bild. Sie ist fertig, bevor das nächste beginnt.
		FSLFootContact Contacts[FSLFootPlacement::FootCount];
		for (int32 Side = 0; Side < FSLFootPlacement::FootCount; ++Side)
		{
			Contacts[Side] = Player.GetResult().GetContact(Side, Input);
			Contacts[Side].Location.Z += Character->GetFootIK()->GetPlacement().GroundCm[Side];
		}
		Character->GetFootIK()->LeavePrints(Contacts);
	}
	Character->GetMotion()->MakeInput(DeltaSeconds, LegFactor, Input);
}

void USLMotionMatchingAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeThreadSafeUpdateAnimation(DeltaSeconds);
	if (bPlays)
	{
		SL_TIMING_SCOPE(SLCharacter, MotionMatching, Animation);
		Player.Advance(Input);
	}
}
