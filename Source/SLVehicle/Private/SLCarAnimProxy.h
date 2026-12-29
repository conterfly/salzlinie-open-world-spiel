// Schreibt die Bewegungen eines Autos im Worker Thread in die Pose.

#pragma once

#include "Animation/AnimInstanceProxy.h"
#include "CoreMinimal.h"
#include "SLCarAnimInstance.h"

struct FSLCarAnimProxy : public FAnimInstanceProxy
{
	explicit FSLCarAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

	/** Game Thread. */
	void SetMoves(const TArray<FSLBoneMove>& NewMoves) { Moves = NewMoves; }

protected:
	virtual bool Evaluate_WithRoot(FPoseContext& Output, FAnimNode_Base* InRootNode) override;

private:
	TArray<FSLBoneMove> Moves;
};
