// Fuß-IK und vorgegebene Haltung im Worker Thread, nach dem AnimGraph von ABP_Character.

#pragma once

#include "Animation/AnimInstanceProxy.h"
#include "CoreMinimal.h"
#include "SLBodyPose.h"
#include "SLFootIKComponent.h"
#include "SLLocomotionAnimInstance.h"

struct FSLLocomotionAnimProxy : public FAnimInstanceProxy
{
	explicit FSLLocomotionAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	/** Game Thread, vor dem Rechnen der Pose. Ohne Figur, z. B. in der Vorschau, bleibt die Pose unverändert. */
	void SetFeet(const USLFootIKComponent* FootIK);

	/** Game Thread. NewPose gilt vom Ort der Figur aus, nullptr ohne Vorgabe. */
	void SetPose(const FSLBodyPose* NewPose, const FSLArmBones& LeftArm, const FSLArmBones& RightArm);

protected:
	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override;

	/** Haltung nach dem AnimGraph, vor der Fuß-IK. */
	virtual void WritePose(FCompactPose& OutPose) {}

private:
	void ApplyFootIK(FCompactPose& OutPose) const;
	void ApplyBodyPose(FCompactPose& OutPose) const;

	FSLFootPlacement Placement;
	FName PelvisBone;
	FSLLegBones Legs[FSLFootPlacement::FootCount];
	bool bHasFeet = false;

	FSLBodyPose BodyPose;
	FSLArmBones Arms[FSLBodyPose::SideCount];
	bool bPosed = false;
};
