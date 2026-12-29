#include "SLCarAnimProxy.h"
#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "BonePose.h"

bool FSLCarAnimProxy::Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode)
{
	Output.ResetToRefPose();
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();

	struct FFound
	{
		FCompactPoseBoneIndex Index;
		const FSLBoneMove* Move;
	};
	TArray<FFound, TInlineAllocator<16>> Found;
	for (const FSLBoneMove& Move : Moves)
	{
		const FCompactPoseBoneIndex Index = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(Bones.GetPoseBoneIndexForBoneName(Move.Bone)));
		if (Index.GetInt() != INDEX_NONE)
		{
			Found.Add({ Index, &Move });
		}
	}
	// Erst die Tür, dann die Scheibe darin.
	Found.Sort([](const FFound& Left, const FFound& Right) { return Left.Index < Right.Index; });

	FCSPose<FCompactPose> MeshSpace;
	MeshSpace.InitPose(Output.Pose);
	for (const FFound& Item : Found)
	{
		FTransform Place = MeshSpace.GetComponentSpaceTransform(Item.Index);
		Place.SetRotation(Item.Move->Turn * Place.GetRotation());
		Place.AddToTranslation(Item.Move->ShiftCm);
		if (Item.Move->bHidden)
		{
			Place.SetScale3D(FVector::ZeroVector);
		}
		// Einzeln, damit Kinder die neue Lage ihrer Eltern sehen.
		const FBoneTransform Moved(Item.Index, Place);
		MeshSpace.SafeSetCSBoneTransforms(MakeArrayView(&Moved, 1));
	}
	FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(MeshSpace, Output.Pose);
	return true;
}
