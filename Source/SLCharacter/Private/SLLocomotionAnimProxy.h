// Fuß-IK im Worker Thread, nach dem AnimGraph von ABP_Character.

#pragma once

#include "Animation/AnimInstanceProxy.h"
#include "CoreMinimal.h"
#include "SLFootIKComponent.h"

struct FSLLocomotionAnimProxy : public FAnimInstanceProxy
{
	explicit FSLLocomotionAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	/** Game Thread, vor dem Rechnen der Pose. Ohne Figur, z. B. in der Vorschau, bleibt die Pose unverändert. */
	void SetFeet(const USLFootIKComponent* FootIK);

protected:
	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override;

private:
	void ApplyFootIK(FCompactPose& Pose) const;

	FSLFootPlacement Placement;
	FName PelvisBone;
	FSLLegBones Legs[FSLFootPlacement::FootCount];
	bool bHasFeet = false;
};
