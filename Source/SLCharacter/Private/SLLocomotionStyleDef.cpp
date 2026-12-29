#include "SLLocomotionStyleDef.h"

float USLLocomotionStyleDef::GetSpeedFactor(ESLGait Gait) const
{
	switch (Gait)
	{
	case ESLGait::Walk:
		return WalkSpeedFactor;
	case ESLGait::Sprint:
		return SprintSpeedFactor;
	default:
		return JogSpeedFactor;
	}
}
