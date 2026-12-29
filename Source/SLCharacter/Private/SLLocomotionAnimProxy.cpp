#include "SLLocomotionAnimProxy.h"

#include "Animation/AnimNodeBase.h"
#include "BoneContainer.h"
#include "BonePose.h"
#include "SLLegMath.h"

namespace
{
	/** Höhe des Fußknochens über der Sohle. */
	constexpr double PoseAnkleCm = 8.0;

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

	using FSLNewBones = TArray<FBoneTransform, TInlineAllocator<13>>;

	/** Bein oder Arm im Raum des Mesh. */
	struct FSLLimbPose
	{
		FCompactPoseBoneIndex UpperIndex{ INDEX_NONE };
		FCompactPoseBoneIndex LowerIndex{ INDEX_NONE };
		FCompactPoseBoneIndex EndIndex{ INDEX_NONE };
		FTransform Upper;
		FTransform Lower;

		/** Fuß oder Hand */
		FTransform End;

		/** false, wenn ein Knochen fehlt. */
		bool Find(const FBoneContainer& Bones, FName UpperName, FName LowerName, FName EndName)
		{
			UpperIndex = FindBone(Bones, UpperName);
			LowerIndex = FindBone(Bones, LowerName);
			EndIndex = FindBone(Bones, EndName);
			return UpperIndex.GetInt() != INDEX_NONE && LowerIndex.GetInt() != INDEX_NONE && EndIndex.GetInt() != INDEX_NONE;
		}

		void Read(FCSPose<FCompactPose>& MeshSpace)
		{
			Upper = MeshSpace.GetComponentSpaceTransform(UpperIndex);
			Lower = MeshSpace.GetComponentSpaceTransform(LowerIndex);
			End = MeshSpace.GetComponentSpaceTransform(EndIndex);
		}

		double GetUpperCm() const { return FVector::Dist(Upper.GetLocation(), Lower.GetLocation()); }
		double GetLowerCm() const { return FVector::Dist(Lower.GetLocation(), End.GetLocation()); }

		/** Bein: Beugt das Knie so, dass der Fuß bei Target liegt. */
		void BendLeg(const FVector& Hip, const FVector& Target, const FVector& KneeDirection, const FQuat& FootRotation, FSLNewBones& OutBones) const
		{
			const FSLLegMath::FPose Bent = FSLLegMath::Solve(Hip, Target, KneeDirection, GetUpperCm(), GetLowerCm());
			AddUpperAndLower(Hip, Bent, OutBones);
			OutBones.Emplace(EndIndex, FTransform(FootRotation, Bent.Ankle, End.GetScale3D()));
		}

		/** Arm: Geführt wird die Handfläche, der Endknochen sitzt am Handgelenk davor. Die Hand dreht sich mit dem Unterarm. */
		void BendArm(const FVector& Shoulder, const FVector& Palm, const FVector& ElbowDirection, FSLNewBones& OutBones) const
		{
			const double LowerCm = GetLowerCm();
			const double ToPalmCm = LowerCm + FSLArmBones::PalmCm;
			const FSLLegMath::FPose Bent = FSLLegMath::Solve(Shoulder, Palm, ElbowDirection, GetUpperCm(), ToPalmCm);
			const FVector ToPalm = Bent.Ankle - Bent.Knee;
			AddUpperAndLower(Shoulder, Bent, OutBones);
			OutBones.Emplace(EndIndex, FTransform(TurnBone(End, End.GetLocation() - Lower.GetLocation(), ToPalm), Bent.Knee + ToPalm * (LowerCm / ToPalmCm), End.GetScale3D()));
		}

	private:
		/** Gedreht wird gegenüber der gelesenen Lage. */
		void AddUpperAndLower(const FVector& Start, const FSLLegMath::FPose& Bent, FSLNewBones& OutBones) const
		{
			const FVector Joint = Lower.GetLocation();
			OutBones.Emplace(UpperIndex, FTransform(TurnBone(Upper, Joint - Upper.GetLocation(), Bent.Knee - Start), Start, Upper.GetScale3D()));
			OutBones.Emplace(LowerIndex, FTransform(TurnBone(Lower, End.GetLocation() - Joint, Bent.Ankle - Bent.Knee), Bent.Knee, Lower.GetScale3D()));
		}
	};

	void WriteBones(FSLNewBones& NewBones, FCSPose<FCompactPose>& MeshSpace, FCompactPose& OutPose)
	{
		// Die Engine verlangt Eltern vor Kindern.
		NewBones.Sort([](const FBoneTransform& Left, const FBoneTransform& Right) { return Left.BoneIndex < Right.BoneIndex; });
		MeshSpace.SafeSetCSBoneTransforms(NewBones);
		FCSPose<FCompactPose>::ConvertComponentPosesToLocalPosesSafe(MeshSpace, OutPose);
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

void FSLLocomotionAnimProxy::SetPose(const FSLBodyPose* NewPose, const FSLArmBones& LeftArm, const FSLArmBones& RightArm)
{
	bPosed = NewPose != nullptr;
	if (bPosed)
	{
		BodyPose = *NewPose;
		Arms[0] = LeftArm;
		Arms[1] = RightArm;
	}
}

bool FSLLocomotionAnimProxy::Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode)
{
	EvaluateAnimationNode_WithRoot(Output, InRootNode);
	// Verknüpfte Ebenen rufen das ebenfalls auf. Die Füße zählen nur einmal, am Ende des Ganzen.
	if (bHasFeet && InRootNode == GetRootNode())
	{
		WritePose(Output.Pose);
		// Im Auto gibt es unter den Füßen keinen Boden, den man suchen könnte.
		if (!bPosed || BodyPose.Feet01 < 1.0)
		{
			ApplyFootIK(Output.Pose);
		}
		if (bPosed)
		{
			ApplyBodyPose(Output.Pose);
		}
	}
	return true;
}

void FSLLocomotionAnimProxy::ApplyFootIK(FCompactPose& OutPose) const
{
	const FBoneContainer& Bones = OutPose.GetBoneContainer();
	const FCompactPoseBoneIndex PelvisIndex = FindBone(Bones, PelvisBone);
	FSLLimbPose LegPoses[FSLFootPlacement::FootCount];
	bool bComplete = PelvisIndex.GetInt() != INDEX_NONE;
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		bComplete &= LegPoses[Index].Find(Bones, Legs[Index].Thigh, Legs[Index].Calf, Legs[Index].Foot);
	}
	if (!bComplete)
	{
		return;
	}

	FCSPose<FCompactPose> MeshSpace;
	MeshSpace.InitPose(OutPose);
	// Das Mesh steht senkrecht und ist nur um Z gedreht, deshalb gelten alle Höhen auch in seinem Raum.
	double PelvisCm = Placement.PelvisCm;
	FVector Targets[FSLFootPlacement::FootCount];
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		FSLLimbPose& Leg = LegPoses[Index];
		Leg.Read(MeshSpace);
		Targets[Index] = Leg.End.GetLocation() + FVector(0.0, 0.0, Placement.GroundCm[Index]);
		// Das Becken sinkt, bis beide Beine reichen.
		const FVector Hip = Leg.Upper.GetLocation();
		PelvisCm = FMath::Min(PelvisCm, FSLLegMath::GetMaxHipHeightCm(Hip, Targets[Index], Leg.GetUpperCm(), Leg.GetLowerCm()) - Hip.Z);
	}

	FSLNewBones NewBones;
	const FVector PelvisStep(0.0, 0.0, PelvisCm);
	FTransform PelvisTransform = MeshSpace.GetComponentSpaceTransform(PelvisIndex);
	PelvisTransform.AddToTranslation(PelvisStep);
	NewBones.Emplace(PelvisIndex, PelvisTransform);

	const FQuat WorldToMesh = GetComponentTransform().GetRotation().Inverse();
	const FVector Forward = WorldToMesh.RotateVector(GetActorTransform().GetRotation().GetForwardVector());
	for (int32 Index = 0; Index < FSLFootPlacement::FootCount; ++Index)
	{
		const FSLLimbPose& Leg = LegPoses[Index];
		const FVector Hip = Leg.Upper.GetLocation();
		// Das Knie zeigt weiter dorthin, wo die Animation es hat. Bei gestrecktem Bein zeigt es nach vorn.
		const FVector KneeDirection = Leg.Lower.GetLocation() - (Hip + Leg.End.GetLocation()) / 2.0 + Forward;
		const FQuat Tilt = FQuat::FindBetweenNormals(FVector::UpVector, WorldToMesh.RotateVector(Placement.Normal[Index]));
		Leg.BendLeg(Hip + PelvisStep, Targets[Index], KneeDirection, Tilt * Leg.End.GetRotation(), NewBones);
	}
	WriteBones(NewBones, MeshSpace, OutPose);
}

void FSLLocomotionAnimProxy::ApplyBodyPose(FCompactPose& OutPose) const
{
	const FBoneContainer& Bones = OutPose.GetBoneContainer();
	const FCompactPoseBoneIndex PelvisIndex = FindBone(Bones, PelvisBone);
	FSLLimbPose LegPoses[FSLBodyPose::SideCount];
	FSLLimbPose ArmPoses[FSLBodyPose::SideCount];
	bool bComplete = PelvisIndex.GetInt() != INDEX_NONE;
	for (int32 Side = 0; Side < FSLBodyPose::SideCount; ++Side)
	{
		bComplete &= LegPoses[Side].Find(Bones, Legs[Side].Thigh, Legs[Side].Calf, Legs[Side].Foot);
		bComplete &= ArmPoses[Side].Find(Bones, Arms[Side].UpperArm, Arms[Side].LowerArm, Arms[Side].Hand);
	}
	if (!bComplete)
	{
		return;
	}

	FCSPose<FCompactPose> MeshSpace;
	MeshSpace.InitPose(OutPose);
	for (int32 Side = 0; Side < FSLBodyPose::SideCount; ++Side)
	{
		LegPoses[Side].Read(MeshSpace);
		ArmPoses[Side].Read(MeshSpace);
	}

	// Vom Ort der Figur in den Raum des Mesh
	const FTransform ToMesh = GetActorTransform().GetRelativeTransform(GetComponentTransform());
	const FQuat Turn = ToMesh.GetRotation();
	const FQuat WantedTurn = Turn * BodyPose.HipsRotation * FRotator(-BodyPose.LeanDeg, 0.0, 0.0).Quaternion() * Turn.Inverse();
	const FQuat HipsTurn = FQuat::Slerp(FQuat::Identity, WantedTurn, BodyPose.Hips01);
	const FVector OldHips = (LegPoses[0].Upper.GetLocation() + LegPoses[1].Upper.GetLocation()) / 2.0;
	const FVector NewHips = FMath::Lerp(OldHips, ToMesh.TransformPosition(BodyPose.Hips), BodyPose.Hips01);

	// Alles über der Hüfte dreht sich mit ihr.
	const auto Carry = [&HipsTurn, &OldHips, &NewHips](const FTransform& Bone)
	{
		return FTransform(HipsTurn * Bone.GetRotation(), NewHips + HipsTurn.RotateVector(Bone.GetLocation() - OldHips), Bone.GetScale3D());
	};
	FSLNewBones NewBones;
	NewBones.Emplace(PelvisIndex, Carry(MeshSpace.GetComponentSpaceTransform(PelvisIndex)));

	const FVector Forward = Turn.RotateVector(BodyPose.HipsRotation.GetForwardVector());
	const FVector Up = Turn.RotateVector(BodyPose.HipsRotation.GetUpVector());
	for (int32 Side = 0; Side < FSLBodyPose::SideCount; ++Side)
	{
		const FSLLimbPose& Leg = LegPoses[Side];
		const FVector Ankle = FMath::Lerp(Leg.End.GetLocation(), ToMesh.TransformPosition(BodyPose.Feet[Side]) + Up * PoseAnkleCm, BodyPose.Feet01);
		const FQuat FootTurn = FQuat::Slerp(FQuat::Identity, Turn * BodyPose.HipsRotation * Turn.Inverse(), BodyPose.Feet01);
		const FVector KneeDirection = Leg.Lower.GetLocation() - (Leg.Upper.GetLocation() + Leg.End.GetLocation()) / 2.0 + Forward;
		Leg.BendLeg(Carry(Leg.Upper).GetLocation(), Ankle, KneeDirection, FootTurn * Leg.End.GetRotation(), NewBones);

		const FSLLimbPose& Arm = ArmPoses[Side];
		const FVector Shoulder = Carry(Arm.Upper).GetLocation();
		const FVector Elbow = Carry(Arm.Lower).GetLocation();
		const FVector Wrist = Carry(Arm.End).GetLocation();
		const FVector OldPalm = Wrist + (Wrist - Elbow).GetSafeNormal() * FSLArmBones::PalmCm;
		const FVector Palm = FMath::Lerp(OldPalm, ToMesh.TransformPosition(BodyPose.Hands[Side]), BodyPose.Hands01[Side]);
		// Der Ellenbogen bleibt auf seiner Seite und zeigt eher nach unten.
		Arm.BendArm(Shoulder, Palm, Elbow - (Shoulder + Wrist) / 2.0 - Up, NewBones);
	}
	WriteBones(NewBones, MeshSpace, OutPose);
}
