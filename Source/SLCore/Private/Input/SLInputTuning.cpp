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
	Result.StickDeadZone = ClampOrDefault(StickDeadZone, MinStickDeadZone, MaxStickDeadZone, Default.StickDeadZone);
	Result.StickExponent = ClampOrDefault(StickExponent, MinStickExponent, MaxStickExponent, Default.StickExponent);
	Result.HoldTime = ClampOrDefault(HoldTime, MinHoldTime, MaxHoldTime, Default.HoldTime);
	return Result;
}
