#include "SLMotionAnimProxy.h"

#include "BoneContainer.h"
#include "BonePose.h"
#include "SLLegMath.h"
#include "SLLog.h"

namespace
{
	/** Diese Gelenke bekommen ihre Lage erst aus der Rechnung für das ganze Bein. */
	bool IsLeg(int32 Joint)
	{
		return Joint >= static_cast<int32>(ESLMotionJoint::ThighL);
	}

	/** Gelenke, deren Knochen in Ruhe woanders hinzeigt als im Standardskelett, z. B. hängende Arme. */
	int32 GetAlignChild(int32 Joint)
	{
		using EJoint = ESLMotionJoint;
		switch (static_cast<EJoint>(Joint))
		{
		case EJoint::UpperArmL:
		case EJoint::LowerArmL:
		case EJoint::UpperArmR:
		case EJoint::LowerArmR:
		case EJoint::ThighL:
		case EJoint::CalfL:
		case EJoint::ThighR:
		case EJoint::CalfR:
			return Joint + 1;
		default:
			return INDEX_NONE;
		}
	}
}

void FSLMotionAnimProxy::FindBones(const FCompactPose& Pose, const FQuat& ToMesh)
{
	const FBoneContainer& Container = Pose.GetBoneContainer();
	BonesSerial = Container.GetSerialNumber();
	bBonesFound = true;
	JointOfBone.Init(INDEX_NONE, Container.GetCompactPoseNumBones());
	for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		// Skelette mit fünf Wirbeln nennen die Mitte spine_03, solche mit drei spine_02. Der oberste Wirbel verrät, welches es ist.
		const bool bShortSpine = Container.GetPoseBoneIndexForBoneName(FSLMotionSkeleton::GetBoneName(static_cast<int32>(ESLMotionJoint::Spine3), false)) == INDEX_NONE;
		const int32 PoseIndex = Container.GetPoseBoneIndexForBoneName(FSLMotionSkeleton::GetBoneName(Joint, bShortSpine));
		Bones[Joint].Index = Container.MakeCompactPoseIndex(FMeshPoseBoneIndex(PoseIndex));
		if (Bones[Joint].Index.IsValid())
		{
			JointOfBone[Bones[Joint].Index.GetInt()] = Joint;
		}
		else if (Joint != static_cast<int32>(ESLMotionJoint::BallL) && Joint != static_cast<int32>(ESLMotionJoint::BallR))
		{
			UE_LOG(LogSLCharacter, Warning, TEXT("Knochen %s fehlt, die Figur bleibt dort steif"), *FSLMotionSkeleton::GetBoneName(Joint, bShortSpine).ToString());
			bBonesFound = false;
		}
	}
	if (!bBonesFound)
	{
		return;
	}

	TArray<FTransform> Rest;
	Rest.SetNum(Container.GetCompactPoseNumBones());
	for (const FCompactPoseBoneIndex Index : Pose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = Container.GetParentBoneIndex(Index);
		Rest[Index.GetInt()] = Container.GetRefPoseTransform(Index);
		if (Parent.IsValid())
		{
			Rest[Index.GetInt()] = Rest[Index.GetInt()] * Rest[Parent.GetInt()];
		}
	}
	for (int32 Joint = 0; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		if (!Bones[Joint].Index.IsValid())
		{
			continue;
		}
		const FTransform& Bone = Rest[Bones[Joint].Index.GetInt()];
		const int32 Child = GetAlignChild(Joint);
		const bool bIsHand = Joint == static_cast<int32>(ESLMotionJoint::HandL) || Joint == static_cast<int32>(ESLMotionJoint::HandR);
		if (Child != INDEX_NONE)
		{
			const FVector Way = Rest[Bones[Child].Index.GetInt()].GetLocation() - Bone.GetLocation();
			Bones[Joint].Rest = FQuat::FindBetweenVectors(Way, ToMesh.RotateVector(FSLMotionSkeleton::GetOffset(Child))) * Bone.GetRotation();
		}
		else if (bIsHand)
		{
			// Die Hand macht die Drehung des Unterarms mit.
			const FBone& LowerArm = Bones[Joint - 1];
			Bones[Joint].Rest = LowerArm.Rest * Rest[LowerArm.Index.GetInt()].GetRotation().Inverse() * Bone.GetRotation();
		}
		else
		{
			Bones[Joint].Rest = Bone.GetRotation();
		}
	}
	for (int32 Side = 0; Side < FSLMotionSkeleton::SideCount; ++Side)
	{
		const FBone& Ball = Bones[FSLMotionSkeleton::GetSide(ESLMotionJoint::BallL, Side)];
		const FVector Ankle = Rest[Bones[FSLMotionSkeleton::GetSide(ESLMotionJoint::FootL, Side)].Index.GetInt()].GetLocation();
		const FVector StandardWay = ToMesh.RotateVector(FSLMotionSkeleton::GetOffset(static_cast<int32>(ESLMotionJoint::BallL))) * LegFactor;
		const FVector BallCm = Ball.Index.IsValid() ? Rest[Ball.Index.GetInt()].GetLocation() : Ankle + StandardWay;
		AnkleToBallCm[Side] = BallCm - Ankle;
		BallHeightCm[Side] = BallCm.Z;
	}
}

void FSLMotionAnimProxy::WritePose(FCompactPose& OutPose)
{
	if (Motion == nullptr)
	{
		return;
	}
	const FTransform ToMesh = GetActorTransform().GetRelativeTransform(GetComponentTransform());
	const FQuat Turn = ToMesh.GetRotation();
	if (JointOfBone.IsEmpty() || BonesSerial != OutPose.GetBoneContainer().GetSerialNumber())
	{
		FindBones(OutPose, Turn);
	}
	if (!bBonesFound)
	{
		return;
	}

	// Alle Höhen gelten vom Boden aus. Der Ursprung des Mesh liegt zwischen den Füßen.
	const FQuat Back = Turn.Inverse();
	const auto GetRotation = [this, &Turn, &Back](const FQuat& Rotation, int32 Joint) { return Turn * Rotation * Back * Bones[Joint].Rest; };
	TArray<FTransform, TInlineAllocator<128>> MeshSpace;
	MeshSpace.SetNum(JointOfBone.Num());
	const auto Write = [&OutPose, &MeshSpace](FCompactPoseBoneIndex Index)
	{
		const FCompactPoseBoneIndex Parent = OutPose.GetParentBoneIndex(Index);
		OutPose[Index] = Parent.IsValid() ? MeshSpace[Index.GetInt()].GetRelativeTransform(MeshSpace[Parent.GetInt()]) : MeshSpace[Index.GetInt()];
		OutPose[Index].NormalizeRotation();
	};
	FSLLegMath::FPose Legs[FSLMotionSkeleton::SideCount];
	for (const FCompactPoseBoneIndex Index : OutPose.ForEachBoneIndex())
	{
		const FCompactPoseBoneIndex Parent = OutPose.GetParentBoneIndex(Index);
		FTransform& Bone = MeshSpace[Index.GetInt()];
		Bone = Parent.IsValid() ? OutPose[Index] * MeshSpace[Parent.GetInt()] : OutPose[Index];
		const int32 Joint = JointOfBone[Index.GetInt()];
		if (Joint == INDEX_NONE)
		{
			continue;
		}
		if (!IsLeg(Joint))
		{
			Bone.SetRotation(GetRotation(Motion->Body.Rotation[Joint], Joint));
			if (Joint == 0)
			{
				Bone.SetLocation(Turn.RotateVector(Motion->Body.Location[0]));
			}
			Write(Index);
			continue;
		}

		const int32 Side = Joint >= static_cast<int32>(ESLMotionJoint::ThighR) ? 1 : 0;
		const FSLMotionResult::FFoot& Foot = Motion->Feet[Side];
		const FSLMotionGlobals& Body = Motion->Body;
		const int32 Thigh = FSLMotionSkeleton::GetSide(ESLMotionJoint::ThighL, Side);
		switch (Joint - Thigh)
		{
		case 0:
		{
			// Die Hüfte des Skeletts sitzt etwas anders, deshalb wird das Bein neu gebeugt.
			const auto GetRefLength = [&OutPose, this](int32 Child) { return OutPose.GetRefPose(Bones[Child].Index).GetTranslation().Size(); };
			const FVector Ball = Turn.RotateVector(Foot.BallCm) + FVector(0.0, 0.0, BallHeightCm[Side] - FSLMotionSkeleton::BallCm);
			const FVector Ankle = Ball - (Turn * Foot.Rotation * Back).RotateVector(AnkleToBallCm[Side]);
			const FVector Knee = Turn.RotateVector(Body.Location[Thigh + 1] - (Body.Location[Thigh] + Body.Location[Thigh + 2]) / 2.0 + Body.Rotation[0].GetForwardVector());
			Legs[Side] = FSLLegMath::Solve(Bone.GetLocation(), Ankle, Knee, GetRefLength(Thigh + 1), GetRefLength(Thigh + 2));
			const FQuat Animated = GetRotation(Body.Rotation[Thigh], Thigh);
			const FVector AnimatedWay = Turn.RotateVector(Body.Location[Thigh + 1] - Body.Location[Thigh]);
			Bone.SetRotation(FQuat::FindBetweenVectors(AnimatedWay, Legs[Side].Knee - Bone.GetLocation()) * Animated);
			break;
		}
		case 1:
		{
			const FQuat Animated = GetRotation(Body.Rotation[Joint], Joint);
			const FVector AnimatedWay = Turn.RotateVector(Body.Location[Joint + 1] - Body.Location[Joint]);
			Bone.SetRotation(FQuat::FindBetweenVectors(AnimatedWay, Legs[Side].Ankle - Legs[Side].Knee) * Animated);
			Bone.SetLocation(Legs[Side].Knee);
			break;
		}
		case 2:
			Bone.SetRotation(GetRotation(Foot.Rotation, Joint));
			Bone.SetLocation(Legs[Side].Ankle);
			break;
		default:
			Bone.SetRotation(GetRotation(Foot.ToeRotation, Joint));
			break;
		}
		Write(Index);
	}
}
