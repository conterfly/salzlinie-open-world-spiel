#include "Input/SLPressTimer.h"

bool FSLPressTimer::Update(bool bIsDown, double Now, ESLPressType PressType, float HoldTime)
{
	if (bIsDown && !bWasDown)
	{
		PressedAt = Now;
		bCancelled = false;
	}

	const bool bReleased = !bIsDown && bWasDown;
	const bool bHeldLongEnough = Now - PressedAt >= static_cast<double>(HoldTime);
	bWasDown = bIsDown;

	if (bCancelled)
	{
		return false;
	}
	switch (PressType)
	{
	case ESLPressType::Tap: return bReleased && !bHeldLongEnough;
	case ESLPressType::Hold: return bIsDown && bHeldLongEnough;
	default: return bIsDown;
	}
}

void FSLPressTimer::CancelPressBefore(double Time)
{
	if (bWasDown && PressedAt <= Time)
	{
		bCancelled = true;
	}
}
