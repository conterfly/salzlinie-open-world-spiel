#include "SLLocomotionAnimProxy.h"

#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "SLLegMath.h"

namespace
{
	/** Ein Bein im Raum des Mesh. */
	struct FSLLegBonePose
	{
		FCompactPoseBoneIndex ThighIndex{ INDEX_NONE };
		FCompactPoseBoneIndex CalfIndex{ INDEX_NONE };
		FCompactPoseBoneIndex FootIndex{ INDEX_NONE };
		FTransform Thigh;
		FTransform Calf;
		FTransform Foot;

		/** Knöchel über dem gefundenen Boden */
		FVector Target = FVector::ZeroVector;
	};

	/** INDEX_NONE, wenn der Knochen fehlt oder im aktuellen LOD entfällt. */
	FCompactPoseBoneIndex FindBone(const FBoneContainer& Bones, FName Name)
	{
		return Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Name)));
	}

	/** Dreht den Knochen so mit, wie sich die Strecke zum nächsten Gelenk dreht. */
	FQuat TurnBone(const FTransform& Bone, const FVector& OldWay, const FVector& NewWay)
	{
		return FQuat::FindBetweenVectors(OldWay, NewWay) * Bone.GetRotation();
	}
}

void FSLLocomotionAnimProxy::SetFeet(const USLFootIKComponent* FootIK)
{
	bHasFeet = FootIK != nullptr;
	if (bHasFeet)
	{
		Placement = FootIK->GetPlacement();
		PelvisBone = FootIK->PelvisBone;
		Legs[0] = FootIK->LeftLeg;
		Legs[1] = FootIK->RightLeg;
	}
}

bool FSLLocomotionAnimProxy::Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode)
{
	EvaluateAnimationNode_WithRoot(Output, InRootNode);
	// Verknüpfte Ebenen rufen das ebenfalls auf. Die Füße zählen nur einmal, am Ende des Ganzen.
	if (bHasFeet && InRootNode == GetRootNode())
	{
		ApplyFootIK(Output.Pose);
	}
	return true;
}

void FSLLocomotionAnimProxy::ApplyFootIK(FCompactPose& Pose) const
{
	const FBoneContainer& Bones = Pose.GetBoneContainer();
	const FCompactPoseBoneIndex PelvisIndex = FindBone(Bones, PelvisBone);
	FSLLegBonePose LegPoses[FSLFootPlacement::FootCount];
	bool bComplete = PelvisIndex.GetInt() != INDEX_NONE;
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		FSLLegBonePose& Leg = LegPoses[Index];
		Leg.ThighIndex = FindBone(Bones, Legs[Index].Thigh);
		Leg.CalfIndex = FindBone(Bones, Legs[Index].Calf);
		Leg.FootIndex = FindBone(Bones, Legs[Index].Foot);
		bComplete &= Leg.ThighIndex.GetInt() != INDEX_NONE && Leg.CalfIndex.GetInt() != INDEX_NONE && Leg.FootIndex.GetInt() != INDEX_NONE;
	}
	if (!bComplete)
	{
		return;
	}

	FCSPose<FCompactPose> MeshSpace;
	MeshSpace.InitPose(Pose);
	// Das Mesh steht senkrecht und ist nur um Z gedreht, deshalb gelten alle Höhen auch in seinem Raum.
	double PelvisCm = Placement.PelvisCm;
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		FSLLegBonePose& Leg = LegPoses[Index];
		Leg.Thigh = MeshSpace.GetComponentSpaceTransform(Leg.ThighIndex);
		Leg.Calf = MeshSpace.GetComponentSpaceTransform(Leg.CalfIndex);
		Leg.Foot = MeshSpace.GetComponentSpaceTransform(Leg.FootIndex);
		Leg.Target = Leg.Foot.GetLocation() + FVector(0.0, 0.0, Placement.GroundCm[Index]);
		// Das Becken sinkt, bis beide Beine reichen.
		const double ThighCm = FVector::Dist(Leg.Thigh.GetLocation(), Leg.Calf.GetLocation());
		const double ShinCm = FVector::Dist(Leg.Calf.GetLocation(), Leg.Foot.GetLocation());
		PelvisCm = FMath::Min(PelvisCm, FSLLegMath::GetMaxHipHeightCm(Leg.Thigh.GetLocation(), Leg.Target, ThighCm, ShinCm) - Leg.Thigh.GetLocation().Z);
	}

	TArray<FBoneTransform, TInlineAllocator<7>> NewBones;
	const FVector PelvisStep(0.0, 0.0, PelvisCm);
	FTransform PelvisTransform = MeshSpace.GetComponentSpaceTransform(PelvisIndex);
	PelvisTransform.AddToTranslation(PelvisStep);
	NewBones.Emplace(PelvisIndex, PelvisTransform);

	const FQuat WorldToMesh = GetComponentTransform().GetRotation().Inverse();
	const FVector Forward = WorldToMesh.RotateVector(GetActorTransform().GetRotation().GetForwardVector());
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		const FSLLegBonePose& Leg = LegPoses[Index];
		const FVector Hip = Leg.Thigh.GetLocation();
		const FVector Knee = Leg.Calf.GetLocation();
		const FVector Ankle = Leg.Foot.GetLocation();
		// Das Knie zeigt weiter dorthin, wo die Animation es hat. Bei gestrecktem Bein zeigt es nach vorn.
		const FVector KneeDirection = Knee - (Hip + Ankle) / 2.0 + Forward;
		const FVector NewHip = Hip + PelvisStep;
		const FSLLegMath::FPose NewLeg = FSLLegMath::Solve(NewHip, Leg.Target, KneeDirection, FVector::Dist(Hip, Knee), FVector::Dist(Knee, Ankle));

		const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, WorldToMesh.RotateVector(Placement.Normal[Index]));
		NewBones.Emplace(Leg.ThighIndex, FTransform(TurnBone(Leg.Thigh, Knee - Hip, NewLeg.Knee - NewHip), NewHip, Leg.Thigh.GetScale3D()));
		NewBones.Emplace(Leg.CalfIndex, FTransform(TurnBone(Leg.Calf, Ankle - Knee, NewLeg.Ankle - NewLeg.Knee), NewLeg.Knee, Leg.Calf.GetScale3D()));
		NewBones.Emplace(Leg.FootIndex, FTransform(Tilt * Leg.Foot.GetRotation(), NewLeg.Ankle, Leg.Foot.GetScale3D()));
	}
	// Die Engine verlangt Eltern vor Kindern.
	NewBones.Sort([](const FBoneTransform& Left, const FBoneTransform& Right) { return Left.BoneIndex < Right.BoneIndex; });
	MeshSpace.SafeSetCSBoneTransforms(NewBones);
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(MeshSpace, Pose);
}
