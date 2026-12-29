#include "SLMotionSkeleton.h"

namespace
{
	struct FJoint
	{
		int32 Parent;
		int32 Mirrored;
		FVector OffsetCm;
		const TCHAR* Bone;

		/** nullptr, wenn alle Skelette diesen Knochen gleich nennen. */
		const TCHAR* FallbackBone;
	};

	/** Maße einer Figur von 1,8 m. Dieselben Zahlen stehen in SourceArt/034_Motion-Matching/rig.py. */
	const FJoint Joints[] = {
		{ INDEX_NONE, 0, { 0.0, 0.0, 0.0 }, TEXT("pelvis"), nullptr },
		{ 0, 1, { 0.0, 0.0, 10.0 }, TEXT("spine_01"), nullptr },
		{ 1, 2, { 0.5, 0.0, 13.0 }, TEXT("spine_03"), TEXT("spine_02") },
		{ 2, 3, { -1.0, 0.0, 14.0 }, TEXT("spine_05"), TEXT("spine_03") },
		{ 3, 4, { -1.0, 0.0, 17.0 }, TEXT("neck_01"), nullptr },
		{ 4, 5, { 2.0, 0.0, 11.0 }, TEXT("head"), nullptr },
		{ 3, 10, { 0.0, -3.0, 12.0 }, TEXT("clavicle_l"), nullptr },
		{ 6, 11, { 0.0, -15.0, 2.0 }, TEXT("upperarm_l"), nullptr },
		{ 7, 12, { 0.0, -29.0, 0.0 }, TEXT("lowerarm_l"), nullptr },
		{ 8, 13, { 0.0, -26.0, 0.0 }, TEXT("hand_l"), nullptr },
		{ 3, 6, { 0.0, 3.0, 12.0 }, TEXT("clavicle_r"), nullptr },
		{ 10, 7, { 0.0, 15.0, 2.0 }, TEXT("upperarm_r"), nullptr },
		{ 11, 8, { 0.0, 29.0, 0.0 }, TEXT("lowerarm_r"), nullptr },
		{ 12, 9, { 0.0, 26.0, 0.0 }, TEXT("hand_r"), nullptr },
		{ 0, 18, { 0.0, -9.0, -5.0 }, TEXT("thigh_l"), nullptr },
		{ 14, 19, { 0.0, 0.0, -FSLMotionSkeleton::ThighCm }, TEXT("calf_l"), nullptr },
		{ 15, 20, { 0.0, 0.0, -FSLMotionSkeleton::CalfCm }, TEXT("foot_l"), nullptr },
		{ 16, 21, { 14.0, 0.0, FSLMotionSkeleton::BallCm - FSLMotionSkeleton::AnkleCm }, TEXT("ball_l"), nullptr },
		{ 0, 14, { 0.0, 9.0, -5.0 }, TEXT("thigh_r"), nullptr },
		{ 18, 15, { 0.0, 0.0, -FSLMotionSkeleton::ThighCm }, TEXT("calf_r"), nullptr },
		{ 19, 16, { 0.0, 0.0, -FSLMotionSkeleton::CalfCm }, TEXT("foot_r"), nullptr },
		{ 20, 17, { 14.0, 0.0, FSLMotionSkeleton::BallCm - FSLMotionSkeleton::AnkleCm }, TEXT("ball_r"), nullptr },
	};
	static_assert(UE_ARRAY_COUNT(Joints) == FSLMotionPose::JointCount);
}

int32 FSLMotionSkeleton::GetParent(int32 Joint)
{
	return Joints[Joint].Parent;
}

const FVector& FSLMotionSkeleton::GetOffset(int32 Joint)
{
	return Joints[Joint].OffsetCm;
}

int32 FSLMotionSkeleton::GetMirrored(int32 Joint)
{
	return Joints[Joint].Mirrored;
}

FName FSLMotionSkeleton::GetBoneName(int32 Joint, bool bFallback)
{
	const FJoint& Item = Joints[Joint];
	return bFallback && Item.FallbackBone != nullptr ? Item.FallbackBone : Item.Bone;
}

FSLMotionGlobals FSLMotionSkeleton::ToGlobals(const FSLMotionPose& Pose)
{
	FSLMotionGlobals Globals;
	Globals.Rotation[0] = Pose.Local[0];
	Globals.Location[0] = Pose.PelvisCm;
	for (int32 Joint = 1; Joint < FSLMotionPose::JointCount; ++Joint)
	{
		const FJoint& Item = Joints[Joint];
		const FQuat& ParentRotation = Globals.Rotation[Item.Parent];
		Globals.Rotation[Joint] = ParentRotation * Pose.Local[Joint];
		Globals.Location[Joint] = Globals.Location[Item.Parent] + ParentRotation.RotateVector(Item.OffsetCm);
	}
	return Globals;
}
