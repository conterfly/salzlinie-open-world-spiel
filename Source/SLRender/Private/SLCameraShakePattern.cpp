#include "SLCameraShakePattern.h"

#include "SLCameraOptions.h"

float USLCameraShakePattern::GetRest01() const
{
	const float Rest01 = FMath::Clamp(1.0f - ElapsedSec / DurationSec, 0.0f, 1.0f);
	return Rest01 * Rest01;
}

void USLCameraShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(DurationSec);
}

void USLCameraShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	ElapsedSec = 0.0f;
}

void USLCameraShakePattern::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params, FCameraShakePatternUpdateResult& OutResult)
{
	ElapsedSec += Params.DeltaTime;
	OutResult.Rotation = GetRotation();
}

void USLCameraShakePattern::ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params, FCameraShakePatternUpdateResult& OutResult)
{
	ElapsedSec = Params.AbsoluteTime;
	OutResult.Rotation = GetRotation();
}

bool USLCameraShakePattern::IsFinishedImpl() const
{
	return ElapsedSec >= DurationSec;
}

void USLCameraShakePattern::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	if (Params.bImmediately)
	{
		ElapsedSec = DurationSec;
	}
}

FRotator USLCameraShakePattern::GetRotation() const
{
	// Sinus statt Zufall: Er beginnt bei 0, also ohne Sprung. Die Achsen haben krumme Verhältnisse, damit kein Muster auffällt.
	const double Phase = UE_DOUBLE_TWO_PI * ShakeHz * ElapsedSec;
	const FRotator Full(PitchDeg * FMath::Sin(Phase), YawDeg * FMath::Sin(Phase * 0.83), RollDeg * FMath::Sin(Phase * 0.61));
	return Full * (GetRest01() * FSLCameraOptions::GetShake01());
}
