#include "Input/SLInputTuning.h"

namespace
{
	float ClampOrDefault(float Value, float Min, float Max, float Default)
	{
		// Ein beschädigter Spielstand kann NaN liefern, das überlebt FMath::Clamp.
		return FMath::IsFinite(Value) ? FMath::Clamp(Value, Min, Max) : Default;
	}
}

FSLInputTuning FSLInputTuning::GetClamped() const
{
	const FSLInputTuning Default;
	FSLInputTuning Result;
	Result.StickDeadZone01 = ClampOrDefault(StickDeadZone01, MinStickDeadZone, MaxStickDeadZone, Default.StickDeadZone01);
	Result.StickExponent = ClampOrDefault(StickExponent, MinStickExponent, MaxStickExponent, Default.StickExponent);
	Result.HoldTimeSec = ClampOrDefault(HoldTimeSec, MinHoldTime, MaxHoldTime, Default.HoldTimeSec);
	return Result;
}
