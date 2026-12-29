// Überträgt eine Haltung des Standardskeletts auf die Knochen des Mesh, im Worker Thread.

#pragma once

#include "BoneIndices.h"
#include "CoreMinimal.h"
#include "SLLocomotionAnimProxy.h"
#include "SLMotionPlayer.h"

struct FSLMotionAnimProxy : public FSLLocomotionAnimProxy
{
	explicit FSLMotionAnimProxy(UAnimInstance* Instance)
		: FSLLocomotionAnimProxy(Instance)
	{
	}

	/** Game Thread. NewMotion muss bis zum nächsten Aufruf bestehen, nullptr = Pose des AnimGraph behalten. */
	void SetMotion(const FSLMotionResult* NewMotion, double NewLegFactor)
	{
		Motion = NewMotion;
		LegFactor = NewLegFactor;
	}

protected:
	virtual void WritePose(FCompactPose& OutPose) override;

private:
	/** Knochen eines Gelenks. */
	struct FBone
	{
		FCompactPoseBoneIndex Index{ INDEX_NONE };

		/** Drehung im Raum des Mesh, wenn die Figur in T-Haltung steht. */
		FQuat Rest = FQuat::Identity;
	};

	/** Sucht die Knochen und rechnet ihre Ruhehaltung in die T-Haltung um. Nur nötig, wenn sich Skelett oder LOD ändern. */
	void FindBones(const FCompactPose& Pose, const FQuat& ToMesh);

	const FSLMotionResult* Motion = nullptr;
	double LegFactor = 1.0;

	FBone Bones[FSLMotionPose::JointCount];

	/** Gelenk zu jedem Knochen der Pose oder INDEX_NONE. */
	TArray<int32> JointOfBone;

	/** Weg vom Fußgelenk zum Ballen und dessen Höhe über dem Boden, im Raum des Mesh in Ruhe. */
	FVector AnkleToBallCm[FSLMotionSkeleton::SideCount] = { FVector::ZeroVector, FVector::ZeroVector };
	double BallHeightCm[FSLMotionSkeleton::SideCount] = { 0.0, 0.0 };

	uint16 BonesSerial = 0;
	bool bBonesFound = false;
};
