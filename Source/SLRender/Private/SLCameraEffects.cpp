#include "SLCameraEffects.h"

#include "Curves/CurveFloat.h"
#include "Engine/Scene.h"
#include "SLCameraMath.h"
#include "SLCameraOptions.h"
#include "SLCameraSettings.h"

namespace
{
	/** Schneller als jedes Bild, die Belichtung springt also sofort. */
	constexpr float InstantSpeed = 1000.0f;
}

UCurveFloat* FSLCameraEffects::CreateNightCurve(UObject& Outer, const USLCameraSettings& Settings)
{
	UCurveFloat* const Curve = NewObject<UCurveFloat>(&Outer);
	Curve->FloatCurve.AddKey(Settings.NightFullEv100, -Settings.NightDimEv100);
	Curve->FloatCurve.AddKey(Settings.NightStartEv100, 0.0f);
	return Curve;
}

void FSLCameraEffects::Apply(const USLCameraSettings& Settings, UCurveFloat* NightCurve, FPostProcessSettings& OutPost)
{
	const bool bSmooth = FSLCameraOptions::IsExposureSmooth();
	// Down gilt, wenn die Szene dunkler wird, das Bild also aufhellt. Up umgekehrt. Beide zählen in Blenden je Sekunde.
	OutPost.bOverride_AutoExposureSpeedDown = true;
	OutPost.AutoExposureSpeedDown = bSmooth ? static_cast<float>(FSLCameraMath::GetExposureSpeed(Settings.BrightenSec, Settings.ExposureRangeEv100)) : InstantSpeed;
	OutPost.bOverride_AutoExposureSpeedUp = true;
	OutPost.AutoExposureSpeedUp = bSmooth ? static_cast<float>(FSLCameraMath::GetExposureSpeed(Settings.DarkenSec, Settings.ExposureRangeEv100)) : InstantSpeed;

	OutPost.bOverride_AutoExposureBiasCurve = true;
	OutPost.AutoExposureBiasCurve = NightCurve;

	OutPost.bOverride_MotionBlurAmount = true;
	OutPost.MotionBlurAmount = FSLCameraOptions::IsMotionBlurOn() ? Settings.MotionBlur01 : 0.0f;

	OutPost.bOverride_VignetteIntensity = true;
	OutPost.VignetteIntensity = FSLCameraOptions::IsVignetteOn() ? Settings.Vignette01 : 0.0f;
}
